## eshw

SystemVerilog implementation of ES

| file | is |
|---|---|
| `es.sv` | the CPU, any word size (`WIDTH`, 16 by default) |
| `memory.sv` | the RAM: block RAM, with a small built-in test program |
| `mcu.sv` | CPU + RAM, exposes the I/O and load pins |
| `tb.sv` | testbench: runs an esasm program on `mcu` and counts cycles |
| `ge.sh` | gate count in NAND2 equivalents with yosys |
| `ac701/` | the Xilinx AC701 board build: UART loader and I/O bridge, host program, constraints |

## CPU

The CPU has three registers, `pc`, `ptr` and `acc`, a 14-state FSM, and one memory access per cycle.
A word read from RAM can only be used as an address one cycle later, so each operand is fetched into `ptr`, `ptr` addresses the next access, and `acc` holds `a - b`. That is all the state it needs.

| instruction | cycles |
|---|---|
| arithmetic, branch not taken | 6 |
| arithmetic, branch taken | 7 |
| input, output | 5 |

Gate count (`ge.sh`, NAND2 = 1 GE):

| `WIDTH` | flip-flops | total |
|---|---|---|
| 16 | 55 | 461 GE |
| 32 | 103 | 870 GE |

Pins: `clk`, `rst`, `addr[]`, `data[]` (inout), `rw` (0 = read), `io` (1 = port access, not RAM), `rd` (1 = halted).
`mcu` passes the I/O cycle through as `io_enable`, `io_addr` (the port), `io_rw`, `io_dout` (the value of an `out`), `io_din` (the answer to an `in`) and `io_clk`.
There is no ready pin, so a device must answer in the same cycle, or stop the clock (as `ac701/io.sv` does).
While `rst` = 1 the CPU is held and `load_we`, `load_addr`, `load_data` write the RAM.

The CPU's `data` pin is the only tri-state net: `es` drives it when `rw` = 1 and `mcu` drives it when `rw` = 0, which synthesis turns into a 2:1 mux.
Everything else has separate inputs and outputs.

The RAM is synchronous so it maps to block RAM.
It is clocked on the falling edge: it samples the address half a cycle after the CPU sets it, and the word is ready half a cycle before the CPU takes it, so the CPU sees it as asynchronous.

The default adder is used: a ripple adder would save about 40 gates but cost speed.

## Simulation

```
make run PROG=../esasm/examples/sort.es             # 32 bit, the esasm default
make run PROG=sort16.es WIDTH=16                    # needs an esasm built with -DES_WORD_SIZE=16
make clean
```

`tb.sv` loads the program straight into the RAM and prints the cycles and ES instructions from reset to halt.
Devices are a subset of esvm's (`../esvm/IO.md`): the query (port 0), console output (port 1, input reads -1), the debug number (port 2) and the random numbers (ports 8 and 9); every other `in` returns 0.
`+max=<cycles>` (default 10^9) stops a program that does not halt.

## Gate count

```
./ge.sh es es.sv                    # WIDTH 16
./ge.sh -P WIDTH=32 es es.sv
make ge WIDTH=32
```

Generic yosys synthesis, flattened. Flip-flops become plain D flip-flops (enables and synchronous resets become logic), ABC maps the logic to NAND2, NOR2 and NOT only, and yosys's CMOS model counts transistors (NAND2 and NOR2 4, NOT 2, flip-flop 16). GE = transistors / 4.
The same flow works for any design, so RAM must be outside the top module: memories inside it are counted as flip-flops.
`YOSYS=<binary>` picks the yosys to run.
