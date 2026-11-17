## eshw

SystemVerilog implementation of ES, with a UART host link and a build for the Xilinx AC701 board

| file | is |
|---|---|
| `es.sv` | the CPU |
| `memory.sv` | the RAM, 64K x 16 block RAM, with a small built-in test program |
| `mcu.sv` | CPU + RAM, exposes the I/O pins |
| `io.sv` | boot loader and I/O bridge over one UART |
| `ac701_top.sv`, `ac701.xdc` | AC701 top level and pin constraints |
| `tb.sv` | testbench: `io` + `mcu`, the host modelled on the UART |
| `eshost.py` | the host: loads a program and serves its I/O with the same ports as esvm |

The words are 16 bit: assemble programs with an esasm built with `-DES_WORD_SIZE=16`.
A program can be at most 65535 words, since address 65535 is the sentinel.

## CPU

The CPU has three registers, `pc`, `ptr` and `acc`, a 14-state FSM, and one memory access per cycle.
A word read from RAM can only be used as an address one cycle later, so each operand is fetched into `ptr`, `ptr` addresses the next access, and `acc` holds `a - b`. That is all the state it needs.
It is about 720 gate equivalents with 52 flops (NAND2 = 1, flop = 5; yosys + abc estimate).

| instruction | cycles |
|---|---|
| arithmetic, branch not taken | 6 |
| arithmetic, branch taken | 7 |
| input, output | 5 |

Pins: `clk`, `rst`, `addr[]`, `data[]` (inout), `rw` (0 = read), `io` (1 = port access, not RAM), `rd` (1 = halted).
`mcu` passes the I/O cycle through as `io_enable`, `io_addr` (the port), `io_rw`, `io_dout` (the value of an `out`), `io_din` (the answer to an `in`) and `io_clk`.
There is no ready pin, so a device must answer in the same cycle, or stop the clock (as `io` does).
While `rst` = 1 the CPU is held and `load_we`, `load_addr`, `load_data` write the RAM.

The CPU's `data` pin is the only tri-state net: `es` drives it when `rw` = 1 and `mcu` drives it when `rw` = 0, which synthesis turns into a 2:1 mux.
Everything else has separate inputs and outputs.

The RAM is synchronous so it maps to block RAM (32 RAMB36 on the AC701's XC7A200T).
It is clocked on the falling edge: it samples the address half a cycle after the CPU sets it, and the word is ready half a cycle before the CPU takes it, so the CPU sees it as asynchronous.

The default adder is used: a ripple adder would save about 40 gates but cost speed.

## Host link (`io.sv`)

One UART, 8N1, 115200 baud on the AC701. Words are sent low byte first.

Loading (at power-up, after the reset button, or after a break from the host):
the CPU is held in reset and the host sends the program as it is, the esasm output.
The upload ends with 100 ms of silence, then the board answers and starts the CPU.

Running: every I/O access of the program becomes a frame to the host, and the CPU's clock is stopped until it is handled.

| direction | bytes | meaning |
|---|---|---|
| board → host | `00 pl ph vl vh` | `out(port, value)` |
| board → host | `01 pl ph` | `in(port)`, the CPU waits for the answer |
| host → board | `vl vh` | the answer to an `in` |
| board → host | `02 nl nh` | loaded `n` words, the CPU starts |
| board → host | `03` | the CPU halted |

A break on the line (low for 20 bit times) starts loading again.

## Host (`eshost.py`)

```
python3 eshost.py /dev/ttyUSB0 program.es [-b 115200] [-v]
```

It implements esvm's ports (see `../esvm/README.md`): the 256x256 screen and the keyboard on 0 and 1,
the random number generator on 2 and 3 (the same xorshift32, so the same seed gives the same numbers as esvm),
the millisecond timer on 4, and the debug console on 31 and 32.
The window opens at the first access to port 0 or 1, so a console program needs no display.
`-v` prints every I/O access.

Needs pyserial (`pip install -r requirements.txt`), and tkinter for the screen and keyboard (on Fedora `python3-tkinter`, on Debian `python3-tk`).

Every access goes over the serial line: an `out` takes about 0.4 ms at 115200 baud and an `in` waits for a USB round trip (about a millisecond).
A full 256x256 frame is five `out`s per pixel, so it takes over two minutes.

## AC701

`ac701_top.sv` turns the 200 MHz board clock into 50 MHz with an MMCM. `io` runs on it all the time, while the `mcu` clock goes through a `BUFGCE` that `io` stops during an I/O access.
The `CPU_RESET` button starts loading again. The LEDs show:

| LED | on when |
|---|---|
| 0 | loading (CPU held in reset) |
| 1 | running |
| 2 | halted |
| 3 | the clock is locked |

Pins (`ac701.xdc`): 200 MHz clock R3/P3, `CPU_RESET` U4, UART in T19 and out U19 (the CP2103 USB-UART), LEDs M26 T24 T25 R26.
The constraints have not been through Vivado yet.

## Simulation

```
make run      # iverilog: upload the built-in program over the UART, run it, dump the RAM
make clean
```

The waveform goes to `es.vcd`.
