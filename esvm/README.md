# esvm

ES runtime for desktop

`ESVM_init()` opens a window for a 256 x 256 framebufferr. The header implements `ES_input` and `ES_output` for `es.h`:

| port | in | out |
|---|---|---|
| 0 | present the frame, returns 0 | pixel: five writes `x y r g b` |
| 1 | state of the selected key; 2 when the window was closed | select a key |
| 2 | random word 0..mask | write new mask |
| 3 | get time since reference | update reference |
| 31 | - | debug console output number |
| 32 | - | debug console output character |
