# esvm

ES runtime for desktop

RAM is exactly the program image and a run past it is unchecked unless `ES_ENABLE_SAFER` is defined

The header implements `ES_input` and `ES_output` for `es.h`:

| port | in | out |
|---|---|---|
| 0 | present the frame on a 256x256 screen, returns 0 | pixel: five writes `x y r g b` |
| 1 | state of the selected key (0 up, 1 down); 2 when the window was closed | select a key |
| 2 | a word that changes between runs, to seed from | seed the random number generator (0 counts as 1) |
| 3 | random word 0..mod-1 | write new mod |
| 4 | milliseconds since the reference, stops at the max signed word | set the reference to now |
| 31 | - | debug console output number |
| 32 | - | debug console output character |

Window events are only processed when the program reads port 0 or 1.
This matters only if the program needs the screen or the keyboard: such a program should read port 0 or 1 regularly,
otherwise key state goes stale, closing the window is never seen and the window is marked "not responding".
A program that only uses the console never has to.

## Keys

The number written to port 1 to select a key:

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

These are the values of `PICOFB_Key` in `picofb.h`.
