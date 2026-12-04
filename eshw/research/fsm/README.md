## fsm

The benchmark program as fixed-function hardware: one FSM with its own datapath per program, RAM outside the
top module like the CPUs, so `../../ge.sh` counts it the same way.

| file | is |
|---|---|
| `ecg_fsm.sv` | the ECG benchmark (`../ecg`) as an FSM |
| `tb.sv` | testbench: samples into the RAM, output words, cycles |
| `Makefile` | `make run` (checked against `../ecg/expected.txt`), `make ge` |

## ecg_fsm

Designed for the smallest gate count, under the same rules as ES:
- one single-port RAM outside the module, one access per cycle, no wait states;
- the variables (32 words), ring buffers and intervals are in the RAM, as on ES and the RISC-V cores;
- no hardware multiplier: multiplication is shift-and-add over the 12 bits of the magnitude, shifts are one bit
  per cycle, `12000 / median` is repeated subtraction.

Datapath: one 32-bit adder/subtractor, a 32-bit accumulator, a 12-bit multiplier register, a 4-bit loop counter,
a 14-bit sample index, the ring indexes (6, 16, 30, 8 entries), the sort indexes, and a 16-bit CRC shift register
(the CRC is a few XOR gates in hardware, a loop on the CPUs). Control: 178 states, one RAM access each.
The samples are in the RAM like for the CPUs; `nsamples` is an input.

Results, 15 s recording:

| | ecg_fsm |
|---|---|
| gates | 3532 GE: 114 flip-flops (456 GE), logic 3076 GE |
| cycles | 321 971 (107 per sample) |
| RAM | 3000 samples + 32 variables + 108 buffer words |

Checked against the reference on the 15 s and 60 s recordings and on the random inputs (see `../ecg/README.md`).

The logic is mostly control: 178 states decoded into the adder, accumulator and address controls, and the address
multiplexer (constants, sample index, six ring and sort address forms). This is why it is larger than ES (870 GE):
an FSM's control grows with the program, while ES keeps the program in memory. A smaller FSM is possible with the
control in a ROM indexed by the state, but that ROM is then program memory and the result is a microcoded machine,
which is the trade-off ES makes. A faster FSM would keep the variables in registers (about 30 x 32 flip-flops more).
