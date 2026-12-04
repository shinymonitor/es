// ecg.h  the ECG benchmark algorithm, freestanding C (no libc), so the same code runs on the host and on RV32I.
//
//   ECG e; ecg_init(&e, emit, user); for each sample: ecg_sample(&e, x); at the end: ecg_finish(&e);
//
// emit() receives the output words in order. See README.md for the algorithm and the output format.

#ifndef ECG_H_
#define ECG_H_

#include <stdint.h>

#define ECG_FS          200     // sampling rate, Hz
#define ECG_SETTLE      100     // samples ignored while the filters settle (0.5 s)
#define ECG_LEARN_END   500     // end of the learning phase (2.5 s)
#define ECG_REFRACTORY  40      // minimum samples between beats (200 ms)
#define ECG_WINDOW      30      // moving-window integration length (150 ms)
#define ECG_SHIFT       10      // magnitude scaling before squaring
#define ECG_MAG_MAX     4095    // magnitude saturation, so squares and the window sum fit 32 bits
#define ECG_RR_COUNT    8       // intervals in the median

typedef void (*ECG_Emit)(void* user, int32_t word);

typedef struct {
    ECG_Emit emit;
    void* user;
    int32_t n;                                  // index of the current sample
    int32_t x6[6], x12[6], i6;                  // x[n-6] and x[n-12]: two rings of 6
    int32_t lp1, lp2;                           // low-pass y[n-1], y[n-2]
    int32_t lp16[16], lp32[16], i16;            // lp[n-16] and lp[n-32]: two rings of 16
    int32_t hpsum;                              // high-pass running sum of the last 32 lp
    int32_t hp1, hp2, hp3, hp4;                 // high-pass history for the derivative
    int32_t sq[ECG_WINDOW], i30;                // squares in the integration window
    int32_t mwi, m1, m2;                        // window sum, and its two previous values
    int32_t learn_max;                          // largest window sum in the learning phase
    int32_t spki, npki;                         // signal and noise peak levels
    int32_t last_beat, have_beat;               // index of the last beat
    int32_t rr[ECG_RR_COUNT], rr_next, rr_count;
    int32_t beats;                              // number of packets sent
} ECG;

static inline void ecg_init(ECG* e, ECG_Emit emit, void* user) {
    char* p = (char*)e;
    for (unsigned i = 0; i < sizeof(*e); i++) p[i] = 0;
    e->emit = emit;
    e->user = user;
}

// CRC-16/CCITT-FALSE (polynomial 0x1021, initial 0xFFFF), one byte
static inline uint32_t ecg_crc_byte(uint32_t crc, uint32_t byte) {
    crc ^= byte << 8;
    for (int i = 0; i < 8; i++) crc = (crc & 0x8000) ? ((crc << 1) ^ 0x1021) & 0xFFFF : (crc << 1) & 0xFFFF;
    return crc;
}

static inline uint32_t ecg_crc_word(uint32_t crc, int32_t w) {
    crc = ecg_crc_byte(crc, (uint32_t)w & 0xFF);            // low 16 bits, low byte first
    return ecg_crc_byte(crc, ((uint32_t)w >> 8) & 0xFF);
}

// stage 6-8: a detected beat at sample index t
static inline void ecg_beat(ECG* e, int32_t t) {
    if (!e->have_beat) { e->have_beat = 1; e->last_beat = t; return; }
    int32_t rr = t - e->last_beat;
    e->last_beat = t;

    e->rr[e->rr_next] = rr;
    e->rr_next = (e->rr_next + 1) % ECG_RR_COUNT;
    if (e->rr_count < ECG_RR_COUNT) e->rr_count++;

    int32_t hr = 0, irregular = 0;
    if (e->rr_count == ECG_RR_COUNT) {
        int32_t s[ECG_RR_COUNT];                            // insertion sort of a copy
        for (int i = 0; i < ECG_RR_COUNT; i++) {
            int32_t v = e->rr[i];
            int j = i - 1;
            while (j >= 0 && s[j] > v) { s[j + 1] = s[j]; j--; }
            s[j + 1] = v;
        }
        int32_t med = (s[ECG_RR_COUNT / 2 - 1] + s[ECG_RR_COUNT / 2]) / 2;
        hr = 60 * ECG_FS / med;
        int32_t dev = rr - med;
        if (dev < 0) dev = -dev;
        irregular = dev > med / 4;
    }

    uint32_t crc = 0xFFFF;
    crc = ecg_crc_word(crc, t);
    crc = ecg_crc_word(crc, rr);
    crc = ecg_crc_word(crc, hr);
    crc = ecg_crc_word(crc, irregular);
    e->emit(e->user, t);
    e->emit(e->user, rr);
    e->emit(e->user, hr);
    e->emit(e->user, irregular);
    e->emit(e->user, (int32_t)crc);
    e->beats++;
}

static inline void ecg_sample(ECG* e, int32_t x) {
    // 1. low-pass: y = 2 y[n-1] - y[n-2] + x - 2 x[n-6] + x[n-12]
    int32_t xd6 = e->x6[e->i6], xd12 = e->x12[e->i6];
    e->x12[e->i6] = xd6;
    e->x6[e->i6] = x;
    e->i6 = e->i6 + 1 == 6 ? 0 : e->i6 + 1;
    int32_t lp = 2 * e->lp1 - e->lp2 + x - 2 * xd6 + xd12;
    e->lp2 = e->lp1;
    e->lp1 = lp;

    // 2. high-pass: sum = sum + lp - lp[n-32]; y = 32 lp[n-16] - sum
    int32_t ld16 = e->lp16[e->i16], ld32 = e->lp32[e->i16];
    e->lp32[e->i16] = ld16;
    e->lp16[e->i16] = lp;
    e->i16 = e->i16 + 1 == 16 ? 0 : e->i16 + 1;
    e->hpsum += lp - ld32;
    int32_t hp = 32 * ld16 - e->hpsum;

    // 3. derivative: 2 y + y[n-1] - y[n-3] - 2 y[n-4]
    int32_t d = 2 * hp + e->hp1 - e->hp3 - 2 * e->hp4;
    e->hp4 = e->hp3; e->hp3 = e->hp2; e->hp2 = e->hp1; e->hp1 = hp;

    // 4. magnitude, scaled and saturated, 5. squared
    int32_t a = (d < 0 ? -d : d) >> ECG_SHIFT;
    if (a > ECG_MAG_MAX) a = ECG_MAG_MAX;
    int32_t sq = a * a;

    // 6. moving-window integration over ECG_WINDOW samples
    int32_t old = e->sq[e->i30];
    e->sq[e->i30] = sq;
    e->i30 = e->i30 + 1 == ECG_WINDOW ? 0 : e->i30 + 1;
    e->mwi += sq - old;

    // 7. peaks of the window sum, adaptive threshold
    int32_t n = e->n++;
    int32_t m = e->mwi, m1 = e->m1, m2 = e->m2;
    e->m2 = m1;
    e->m1 = m;
    if (n < ECG_SETTLE) return;
    if (n < ECG_LEARN_END) {
        if (m > e->learn_max) e->learn_max = m;
        if (n == ECG_LEARN_END - 1) { e->spki = e->learn_max / 2; e->npki = e->learn_max / 8; }
        return;
    }
    if (!(m1 > m2 && m1 >= m)) return;                      // peak at n - 1
    int32_t threshold = e->npki + (e->spki - e->npki) / 4;
    if (m1 > threshold && (!e->have_beat || n - 1 - e->last_beat > ECG_REFRACTORY)) {
        e->spki += (m1 - e->spki) / 8;
        ecg_beat(e, n - 1);
    } else {
        e->npki += (m1 - e->npki) / 8;
    }
}

static inline void ecg_finish(ECG* e) {
    e->emit(e->user, e->beats);
}

#endif // ECG_H_
