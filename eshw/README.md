## eshw

SystemVerilog implementaiton of ES

`es.sv` is the CPU, `memory.sv` the RAM, and `mcu.sv` joins them and exposes the IO pins. 

The CPU has three registers, `pc`, `ptr` and `acc`, a 14-state FSM, and one memory access per cycle. 
A word read from RAM can only be used as an address one cycle later, so each operand is fetched into `ptr`, `ptr` addresses the next access, and `acc` holds `a - b`. That is all the state it needs. 
It is about 720 gate equivalents with 52 flops (NAND2 = 1, flop = 5; yosys + abc estimate).

| instruction | cycles |
|---|---|
| arithmetic, branch not taken | 6 |
| arithmetic, branch taken | 7 |
| input, output | 5 |

Pins: `clk`, `rst`, `addr[]`, `data[]` (inout), `rw` (0 = read), `io` (1 = port access, not RAM), `rd` (1 = halted). 
`mcu` passes the I/O cycle through as `io_enable`, `io_addr` (the port), `io_rw`, `io_data` and `io_clk`. 
There is no ready pin, so a device must answer in the same cycle.

The default adder is used: a ripple adder would save about 40 gates but cost speed.

```
make build && make run
```
