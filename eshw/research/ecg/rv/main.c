// main.c  the ECG benchmark on a bare RISC-V core: samples from memory, output words to a port.
//
// Memory map (the same for every core's testbench):
//   0x00000000  RAM, 64 KiB: code, samples, stack
//   0x80000000  OUT:  a write prints the word (signed decimal, one per line)
//   0x80000004  HALT: a write stops the simulation

#include <stdint.h>
#include "../ecg.h"

#define OUT  (*(volatile int32_t*)0x80000000u)
#define HALT (*(volatile int32_t*)0x80000004u)

extern const int32_t nsamples;
extern const int32_t samples[];

static void emit(void* user, int32_t word) {
    (void)user;
    OUT = word;
}

int main(void) {
    ECG e;
    ecg_init(&e, emit, 0);
    for (int32_t i = 0; i < nsamples; i++) ecg_sample(&e, samples[i]);
    ecg_finish(&e);
    HALT = 0;
    for (;;) {}
}
