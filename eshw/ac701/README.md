## ac701

ES on the Xilinx AC701 (Artix-7 XC7A200T), 32-bit words: programs are assembled with the default esasm.
The board has no devices of its own: a host program on a PC loads the program over the board's USB-UART and serves every I/O access.

| file | is |
|---|---|
| `ac701_top.sv`, `ac701.xdc` | top level (`mcu` from `..` + `io`) and pin constraints |
| `io.sv` | boot loader and I/O bridge over one UART |
| `tb.sv` | testbench: `io` + `mcu`, the host modelled on the UART |
| `eshost.py`, `requirements.txt` | the host program |

The RAM is 64K words (64 RAMB36), so a program can be at most 65536 words.

## Clocks and LEDs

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

## Host link (`io.sv`)

One UART, 8N1, 115200 baud. A word is 4 bytes, low byte first (`WIDTH` / 8 bytes: `io.sv` works for any multiple of 8).

Loading (at power-up, after the reset button, or after a break from the host):
the CPU is held in reset and the host sends the program as it is, the esasm output.
The upload ends with 100 ms of silence, then the board answers and starts the CPU.

Running: every I/O access of the program becomes a frame to the host, and the CPU's clock is stopped until it is handled.

| direction | bytes | meaning |
|---|---|---|
| board → host | `00` port value | `out(port, value)` |
| board → host | `01` port | `in(port)`, the CPU waits for the answer |
| host → board | value | the answer to an `in` |
| board → host | `02` n | loaded n words, the CPU starts |
| board → host | `03` | the CPU halted |

A break on the line (low for 20 bit times) starts loading again.

## Host (`eshost.py`)

```
pip install -r requirements.txt
python3 eshost.py /dev/ttyUSB0 program.es [-b 115200] [-v]
```

It implements the ES I/O standard (`../../esvm/IO.md`) with the same ports as esvm: the query on 0, the console on 1
(stdin and stdout of `eshost.py`), the debug number on 2, the 256x256 screen on 3-6, the keyboard on 7, the random
numbers on 8 and 9 (the same xorshift32, so the same seed gives the same numbers as esvm) and the timer on 10 and 11.
The board forwards every port, so all of them, the required ones too, are in the host.
The window opens at the first access to the screen or keyboard, so a console program needs no display.
The serial port is read by a background thread, so frames keep arriving while the host waits on the timer.
`-v` prints every I/O access.

tkinter (screen and keyboard) cannot be installed with pip: on Fedora it is `python3-tkinter`, on Debian `python3-tk`.

Every access goes over the serial line: an `out` takes about 0.8 ms at 115200 baud and an `in` waits for a USB round trip (about a millisecond).
A full 256x256 frame is three `out`s per pixel, so it takes about two and a half minutes.

## Simulation

```
make run      # upload the program built into memory.sv over the UART, run it, dump the RAM
make clean
```

The waveform goes to `ac701.vcd`.
