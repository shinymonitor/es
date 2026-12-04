## ecg

The comparison benchmark: a heart-rate monitor, the core of every wearable and implantable ECG device.
One program with one goal (a heartbeat packet per beat) that runs a chain of different algorithms, so no single
operation dominates the result:

| stage | does | exercises |
|---|---|---|
| 1. low-pass | `lp = 2 lp[n-1] - lp[n-2] + x - 2 x[n-6] + x[n-12]` | add/subtract, delay lines |
| 2. high-pass | `sum += lp - lp[n-32]`, `hp = 32 lp[n-16] - sum` | ring buffers |
| 3. derivative | `d = 2 hp + hp[n-1] - hp[n-3] - 2 hp[n-4]` | add/subtract |
| 4. magnitude | `a = min(abs(d) >> 10, 4095)` | shift, saturation |
| 5. square | `sq = a * a` | multiplication |
| 6. integration | sum of the last 30 `sq` (150 ms) | ring buffer |
| 7. detection | peaks of the sum against an adaptive threshold, 200 ms refractory period | comparisons, branches, state |
| 8. beat | interval, median of the last 8 intervals, heart rate, irregular-beat flag | sorting, division |
| 9. packet | CRC-16 over the packet, sent to the output | bit operations, output |

Stages 1-3 and 6-7 are the integer filters of Pan and Tompkins, "A Real-Time QRS Detection Algorithm",
IEEE Trans. Biomed. Eng. 32(3), 1985, at their 200 Hz. Simplified against the paper: one threshold pair on the
integrated signal only (no thresholds on the filtered signal, no search-back for missed beats, no T-wave check),
a fixed learning phase, and the high-pass scaled by 32 instead of divided by 32.

| file | is |
|---|---|
| `ecg.h` | the algorithm in freestanding C (no libc): **the specification**, and the RISC-V source |
| `ecg.c` | the reference: samples on stdin, output words on stdout |
| `ecg.esasm` | the ES implementation |
| `gen.c` | the input: synthetic ECG, integer only, so it is identical on every machine |
| `esrun.c` | headless ES runner: console output and instruction count |
| `Makefile` | builds and checks everything |
| `rv/` | the RISC-V build of `ecg.h`: driver, startup, linker script, software multiply/divide, ELF to hex |

The other implementations: `../fsm` (`ecg_fsm.sv`), and `ecg.h` on `../picorv32` and `../serv`
(`make run` in each directory; every one compares its output with `expected.txt`).

```
make check            # ES against the reference, prints the instruction count
make sim              # the same on ../../es.sv (iverilog): cycles, and the output against the reference (~1.5 min)
make SECONDS=60 check # a longer recording (1..120 s, default 15)
make clean
```

## Specification

`ecg.h` is normative; this is a summary. Input: samples `x` of a 12-bit ADC (0..4095) at 200 Hz.
All arithmetic is on signed 32-bit integers and division is C division (rounds toward zero).
Sample `n` (from 0) goes through stages 1-6, then:

- `n < 100`: nothing (the filters settle).
- `100 <= n < 500`: learning, `max` = the largest integrated value. At `n = 499`: `spki = max / 2`, `npki = max / 8`.
- `n >= 500`: the integrated value at `n - 1` is a peak if it is greater than the value before it and not less than
  the value after it. A peak above `npki + (spki - npki) / 4`, and more than 40 samples after the last beat, is a beat
  and `spki += (peak - spki) / 8`; any other peak is noise and `npki += (peak - npki) / 8`.

The first beat only sets the reference. Every later beat at sample `t` sends a packet of five words:

| word | is |
|---|---|
| `t` | sample index of the beat (the detector delays it by a constant ~30 samples) |
| `rr` | samples since the previous beat |
| `hr` | `12000 / median`, beats per minute, once 8 intervals are known, else 0 |
| `irregular` | 1 if `abs(rr - median) > median / 4`, else 0 |
| `crc` | CRC-16/CCITT-FALSE (polynomial 0x1021, initial 0xFFFF) over the low 16 bits of the four words, low byte first |

`median` is the mean of the 4th and 5th of the last 8 intervals sorted. After the last sample, one word: the number of packets.
An implementation is correct when it produces exactly the same words as `ecg.c`; it may compute them in any way.

Ranges: for any input 0..4095 every intermediate value fits a signed 32-bit word with room to spare
(`abs(lp) <= 36 * 4095`, `abs(hp) <= 62 * 36 * 4095`, `abs(d) <= 6 * 62 * 36 * 4095 < 2^26`, the integrated sum
`<= 30 * 4095^2 < 2^29`), so no implementation has to care about overflow, and comparisons can be done by subtraction.
32-bit words are required.

## Input

`gen` makes a recording: P, QRS and T waves as triangles, the rhythm going from 72 to 96 bpm and back, one
premature beat and the pause after it (flagged as irregular), and on top baseline wander, 50 Hz mains and noise.
The default 15 s is 3000 samples and gives 16 packets.

The samples are in memory (an `arr` appended to the program), the way a microcontroller's ADC fills a buffer by DMA.
Report their memory separately from the program's: they are the same 3000 words for every implementation.
An FSM can take them as a stream instead.

Checked: ES and the reference agree on the 15 s and 60 s recordings, and on 2000 samples of uniform random
input and of random full-scale (0 / 4095) input, which exercise saturation, noise peaks and irregular intervals.

## Results (15 s recording)

Every implementation prints exactly the reference output. Cycles from reset to the last output, RAM without wait states.

| | gates (GE) | code | cycles | per sample | minimum clock |
|---|---|---|---|---|---|
| ES (`es.sv`, 32-bit) | 870 | 290 instructions = 4640 bytes | 9 661 793 | 3221 | 644 kHz |
| FSM (`ecg_fsm`) | 3532 | none (in the gates) | 321 971 | 107 | 21 kHz |
| SERV, RV32I (`serv_top`, register file in RAM) | 1821 | 2000 bytes | 28 086 007 | 9362 | 1.87 MHz |
| PicoRV32, RV32I | 21 619 | 2000 bytes | 2 447 189 | 816 | 163 kHz |
| PicoRV32, RV32IM | 27 821 | 1528 bytes | 1 523 288 | 508 | 102 kHz |
| PicoRV32, RV32IMC | | 1080 bytes | 1 561 152 | 520 | 104 kHz |

- Instructions: ES 1 477 882 (493 per sample, 6.54 cycles each); RV32I 477 235 (5.13 cycles each on PicoRV32,
  58.9 on SERV); RV32IM 317 267.
- Code: ES is the whole program image minus the data; RISC-V is `.text` of the linked program (`clang -Os`), with
  startup and, for RV32I, the software multiply and divide in `rv/libgcc.c`.
- Data besides the 3000 samples: ES 210 words (header, variables, constants, return addresses, buffers), the FSM 140 words, RISC-V
  the `ECG` struct on the stack. SERV also keeps its 32 registers (1024 bits) in RAM; `serv_rf_top` counting that RAM
  as flip-flops is 14 341 GE.
- Gates: `../../ge.sh`, default options except as named (PicoRV32 with counters on; see `../README.md`).
- Minimum clock: cycles per sample x 200 Hz, the slowest clock that keeps up with the signal (lower is better).

First reading: ES is the smallest design, 2.1x smaller than SERV and 4x smaller than this FSM, at 2.9x
SERV's speed and 4x PicoRV32's cycles. The FSM is the fastest by far but its control logic grows with the program
(see `../fsm/README.md`). Code density is ES's weak point: 2.3x RV32I (code and data: 5480 bytes against 2424).

The ES program was 755 instructions (12 080 bytes) with the macros expanded inline. It is now 290: division and
multiplication are subroutines called in one instruction (`ecg.esasm` header), comparisons use the bare
instruction `sbl`, the ring buffers are walked with pointers, and the low-pass filter is three running sums.
The cycles went down slightly (9 813 610 before).

Not measured yet: cycles per stage, and power.
