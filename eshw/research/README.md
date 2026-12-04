## research

Comparison of ES against two RISC-V cores and hand-written FSMs: gate count, code density, power and cycles.

| dir | is |
|---|---|
| `main.tex` | the thesis, one file with its figures (TikZ and pgfplots) |
| `serv/` | SERV, bit-serial RV32I: the smallest RISC-V, with a testbench (`tb.sv`, `Makefile`) |
| `picorv32/` | PicoRV32, multi-cycle RV32I: small but conventional, with a testbench (`tb.sv`, `Makefile`) |
| `ecg/` | the benchmark: ECG heart-rate monitor, C reference (the specification) and ES program |
| `fsm/` | the benchmark as fixed-function FSMs (`ecg_fsm.sv`) |

ES itself is `..` (CPU `es.sv`, testbench `tb.sv`, gate count `ge.sh`) and `../../esasm` (programs).

## Running the benchmark

```
make -C ecg check sim            # ES: emulator, then es.sv
make -C fsm run
make -C picorv32 run             # ARCH=rv32i (default), rv32im, rv32imc
make -C serv run                 # ~15 minutes in iverilog
```

Each run prints its cycles and compares its output with the reference (`ecg/expected.txt`). Results: `ecg/README.md`.
Needs iverilog, a C compiler, and for the RISC-V program clang with the RISC-V target and `ld.lld`
(Fedora: `dnf install clang lld`). Gate counts need yosys (`make ge` in each directory).

## Imported cores

Only the RTL and the licence are copied, unmodified; `tb.sv` and `Makefile` in each directory are ours.

| core | source | commit | licence |
|---|---|---|---|
| SERV | https://github.com/olofk/serv `rtl/` (the `core` fileset of `serv.core` and `serv_synth_wrapper.v`) | `f200eb2ed7b69ac1c6b8eddd47654522aeee5ce8` (2026-08-25) | ISC, `serv/LICENSE` |
| PicoRV32 | https://github.com/YosysHQ/picorv32 `picorv32.v` | `ef203c2b0a3fb793280f5114941416c425c5b461` (2026-09-07) | ISC, `picorv32/COPYING` |

## Gate count

`../ge.sh` for every design (NAND2 = 1 GE, RAM outside the top module):

```
../ge.sh -P WIDTH=32 es ../es.sv
make -C fsm ge
make -C serv ge                  # serv_top
make -C picorv32 ge              # ARCH=rv32i, rv32im, rv32imc
```

Default parameters except as named. Not final: the configurations still have to be chosen (below).

| design | flip-flops | total |
|---|---|---|
| ES, 32 bit | 103 | 870 GE |
| SERV `serv_top` (register file in RAM, not counted) | 163 | 1821 GE |
| SERV `serv_rf_top` (register file RAM counted as flip-flops) | 1336 | 14341 GE |
| PicoRV32 RV32I (register file of 31 x 32 flip-flops, counters on) | 1598 | 21619 GE |
| PicoRV32 RV32IM (`ENABLE_MUL`, `ENABLE_DIV`) | | 27821 GE |
| `ecg_fsm` (the ECG benchmark only) | 114 | 3532 GE |

To decide before the numbers are final:
- the register file: SERV keeps it in RAM, PicoRV32 in flip-flops. Count it for both or for neither, and say so.
- PicoRV32 options: counters, misaligned access and illegal instruction traps, the dual-port register file.
- multiplication: ES, plain RV32I and `ecg_fsm` have none in hardware (software or sequential shift-and-add);
  RV32IM is the comparison with one. The ECG benchmark has one multiply per sample (stage 5), so it does not dominate.
