# ES I/O standard, version 1

How an ES program talks to devices, on any machine: esvm, the hardware testbench, an FPGA board, a chip.

ES has one input and one output form (`es.h`):

```
SENT b c d     mem[c] = in(b)        read a word from port b
a SENT c d     out(c, mem[a])        write a word to port c
```

A port is an unsigned word. Every in and out is one word, signed. A machine is any implementation of `in` and `out`.

## Rules

- **Required:** the query device on port 0 and the console on port 1. Every machine has both, at those ports.
- **Optional:** everything else. A program finds what is there with the query device and handles the rest in
  software (or stops with a message on the console).
- A port with no device reads 0 and ignores writes. Reading or writing any port never fails.
- Devices that need several ports take consecutive ports, from the device's first port. The ports are named
  `+0`, `+1`, ... below.
- An optional device should be at its recommended port. A machine may put it elsewhere; a program that only
  uses the recommended ports does not run there, a program that scans does.
- No device does heavy work: everything below is a register, a counter or a comparison in hardware, except the
  modulo of the random numbers (a divider, or a serial one that stalls the CPU).

## Port 0: query

| | |
|---|---|
| out | select a port |
| in | the type of the device whose first port is the selected one, 0 if none. The selected port 0 gives the version of this standard instead (1) |

The selection stays until the next out and is 0 after reset, so reading port 0 first gives the version.
A machine without this standard reads 0 there.

To find a device: check its recommended port first (one out, one in), and only if it is not there, scan the ports
from 1 up to a bound such as 255. A full scan of a 16-bit port space is about 130 000 instructions.

## Types

A type number names one device and its protocol, exactly: a device that behaves differently gets a new number.
The numbers are words. The standard assigns them from 1 up and keeps them below 2^15, so they are the same on
16-bit and 32-bit machines. Negative numbers are never assigned: they are free for machine-specific devices.
A newer version of this standard only adds types and never changes one.

| type | device | ports | recommended first port | required |
|---|---|---|---|---|
| 1 | console | 1 | 1 (fixed) | yes |
| 2 | debug number output | 1 | 2 | |
| 3 | screen | 4 | 3 | |
| 4 | keyboard | 1 | 7 | |
| 5 | random numbers | 2 | 8 | |
| 6 | timer | 2 | 10 | |
| 7 | storage | 3 | 12 | |

The recommended layout, as a whole:

| port | device | in | out |
|---|---|---|---|
| 0 | query | type of the selected port (version for port 0) | select a port |
| 1 | console | next character, -1 if none | character |
| 2 | debug number | 0 | print the number |
| 3 | screen x | width | set x |
| 4 | screen y | height | set y |
| 5 | screen color | 0 | channel: r, g, then b draws the pixel |
| 6 | screen present | 1 if the screen was closed, 0 if not | present the frame |
| 7 | keyboard | state of the selected key, then select the next key | select a key |
| 8 | random seed | a word that differs between runs | seed |
| 9 | random value | next random number, mod applied | set mod |
| 10 | timer | milliseconds since the reference | set the reference to now |
| 11 | timer wait | 0 | wait until the timer reaches the word |
| 12 | storage address high | size, high 16 bits | set the address, high 16 bits |
| 13 | storage address low | size, low 16 bits | set the address, low 16 bits |
| 14 | storage data | the word at the address, then the address + 1 | write the word at the address, then the address + 1 |

## 1: console

| port | in | out |
|---|---|---|
| +0 | the next character, -1 if none is waiting | write a character |

- A character is one word. 0..127 are ASCII; the newline is 10. Other values are up to the machine (esvm reads
  and writes bytes, so UTF-8 passes through as a sequence of bytes).
- Input never waits. A program that needs a character polls until it is not -1.
  (Waiting can be built from polling in software; polling cannot be built from waiting.)
- Output never loses a character: the machine stalls the CPU until it can take it (or buffers it).
- On hardware it is a UART (serial line); in an emulator, the terminal (stdin and stdout). esvm and eshost read a
  terminal key by key: no echo by the terminal and no enter needed (the program echoes what it wants to show).

## 2: debug number output

| port | in | out |
|---|---|---|
| +0 | 0 | write the word as a signed decimal number and a newline |

For debugging and testing only, where printing numbers in software is in the way. Real programs convert numbers to
characters themselves and use the console.

## 3: screen

| port | in | out |
|---|---|---|
| +0 x | width | set x |
| +1 y | height | set y |
| +2 color | 0 | a colour channel: red, green, then blue. The blue write draws the pixel at (x, y) and advances |
| +3 present | 1 if the screen was closed, 0 if not | present the frame (the word is ignored) |

- (0, 0) is the top left. Width and height are fixed for a machine (esvm: 256 x 256).
- A channel is the low 8 bits of the word, 0..255.
- Advancing: x + 1; past the last column, x = 0 and y + 1; past the last row, y = 0. A whole frame is
  `x = 0, y = 0`, then 3 writes per pixel.
- The channel sequence restarts at red on every write to x, y or present. A pixel with only red or red and green
  written is never drawn.
- A pixel at x >= width or y >= height is not drawn (it still advances).
- The frame starts black and keeps its pixels between presents. Drawing goes to a hidden frame; present shows it.
- Once the screen is closed (the window closed by the user), drawing does nothing and present reads 1 forever.
  A program should then stop.

## 4: keyboard

| port | in | out |
|---|---|---|
| +0 | the state of the selected key (1 down, 0 up), then select the next key | select a key |

- One key: select it, read it (2 accesses). Many keys: select the first, read them in order (1 access per key).
- Keys are numbered below. Key 0 and numbers past the last key read 0.
- The state is the key's state when the machine last looked. On esvm that is the last select or present.

| key | number |
|---|---|
| `a` .. `z` | 1 .. 26 |
| `0` .. `9` | 27 .. 36 |
| `F1` .. `F12` | 37 .. 48 |
| up, down, left, right | 49, 50, 51, 52 |
| escape, space, enter, tab | 53, 54, 55, 56 |
| backspace, delete, insert | 57, 58, 59 |
| home, end, page up, page down | 60, 61, 62, 63 |
| left / right shift | 64, 65 |
| left / right ctrl | 66, 67 |
| left / right alt | 68, 69 |
| left / right super | 70, 71 |
| `-` `=` `[` `]` `\` | 72, 73, 74, 75, 76 |
| `;` `'` `,` `.` `/` `` ` `` | 77, 78, 79, 80, 81, 82 |
| caps lock | 83 |

## 5: random numbers

| port | in | out |
|---|---|---|
| +0 seed | a word that differs between runs, to seed from | seed the generator (0 counts as 1) |
| +1 value | the next random number: the generator's word modulo mod, or the word itself when mod is 0 | set mod (unsigned) |

- The generator is xorshift32 (`x ^= x << 13; x ^= x >> 17; x ^= x << 5`), seed 1 and mod 0 after reset, so a
  seeded program gives the same numbers on every machine, also with 16-bit words: the modulo is taken of the
  32-bit word, and then the value is cut to the word size.
- mod 0 gives the full word: the modulo 2^32 (or 2^16) cannot be written as a word.

## 6: timer

| port | in | out |
|---|---|---|
| +0 timer | milliseconds since the reference, stops at the largest signed word | set the reference to now (the word is ignored) |
| +1 wait | 0 | wait until the timer reaches the word (no wait if it already has) |

- The reference is the machine's start until the first write.
- Frame pacing: `out(wait, 16); out(timer, 0)` once per frame.
- On a 16-bit machine the timer stops at 32 767 ms: reset it more often than every 32 s.

## 7: storage

Persistent words, addressed one by one: a flat array that keeps its contents when the machine is off.

| port | in | out |
|---|---|---|
| +0 address high | the size in words, high 16 bits | set bits 16..31 of the address (the low 16 bits of the word) |
| +1 address low | the size in words, low 16 bits | set bits 0..15 of the address (the low 16 bits of the word) |
| +2 data | the word at the address, 0 past the end; then the address + 1 | write the word at the address; then the address + 1 |

- The address is 32 bits, written as two 16-bit halves on every word size, so a program for both word sizes
  addresses the same way. On a 16-bit machine a half above 32 767 reads as a negative word: the bits are the same.
- A storage word is a machine word: a storage written by a 32-bit machine holds 32-bit words.
- The address is 0 after reset. Reading and writing go on from the address, so a run of words needs the address
  once: `out(high, 0); out(low, 100)`, then 50 reads give the words 100..149.
- Writing past the end grows the storage up to its capacity, which is the machine's (the size says what is in
  use, not the capacity). Words between the old end and a write past it read 0.
- Writes are kept at once: a machine that stops after a write still has it.
- esvm keeps the storage in a file given on its command line, `esvm program.es storage.bin` (created if missing),
  as little-endian words like a `.es` program, up to 2^24 words. Without the file there is no storage device.
