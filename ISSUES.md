# Issues

Open bugs, inconsistencies and possible improvements.

### Needs a Vivado run

- Check that `memory.sv` is inferred as block RAM (64 RAMB36 for the 32-bit AC701 build) and that the CPU's `data` net (driven by `es` when `rw` = 1, by `mcu` otherwise) becomes a mux without warnings.
- Check timing: the RAM's falling-edge clock leaves half a cycle (10 ns at 50 MHz) for the address path and half for the read data path.

### Thesis (`research/main.tex`)

- Not measured yet: power and energy per task, maximum clock frequency (timing analysis in one technology for every
  design), a subleq version of the benchmark for the code density claim.

## Later

## TODO

- os.esasm
