# Arguments

The ES instruction set is fixed. This file collects the questions and critiques a reviewer is likely to raise,
argues each from both sides, and decides whether anything in the project should change.
"Change" here means the specification, the documentation, the tools or the thesis. None of the verdicts
change the instruction itself.

```
a b c d        c = a - b ; if (c <= 0) goto d ; else pc += 4
a == SENTINEL  input   mem[c] = in(b)
b == SENTINEL  output  out(c, mem[a])
d == SENTINEL  halt, when the branch is taken
```

## Instruction format

### 1. Why can three of the four operands be the sentinel, but not `c`?

**Against.** It looks arbitrary. A fourth escape on `c` is free in hardware (one more comparator) and could
mean something useful, e.g. "compare and branch without writing", which every conditional jump now does by
writing into the scratch cell `Z` or `P`.

**For.** Each escape sits on the operand that is not needed by the operation it replaces:
input has no minuend (`a`), output has no subtrahend (`b`), halt has no target (`d`).
`c` is needed by everything: input writes to it, output uses it as the port, subtraction writes to it.
There is nothing left for it to mean without taking a meaning away. A "discard" escape saves no instructions
(the scratch cell does the same job) and only adds a case to the hardware and the reference.

**Verdict.** No change. Say this in the thesis: the escapes are placed on the operands each operation does not use.

### 2. What does `c == SENTINEL` do in an arithmetic or input instruction?

**Against.** Nothing says, and the implementations disagree:
`es.h` writes `memory[SENTINEL]`, which is past the end of the array (undefined behaviour in C, caught only
with `ES_ENABLE_SAFER`); `eshw` writes RAM word `SENTINEL` modulo the RAM size. A specification with a hole
the implementations fill differently is a bug.

**For.** No correct program does it: esasm never emits it, and the address is not part of the usable memory.

**Verdict. Change the specification:** `c == SENTINEL` (and any address outside the memory) is undefined;
esasm never produces it, `ES_ENABLE_SAFER` stops on it. This costs nothing and closes the hole.

### 3. What if both `a` and `b` are the sentinel?

**Against.** Two escapes in one instruction is ambiguous on paper.

**For.** `es.h` and `es.sv` test `a` first, so it is an input from port `SENTINEL`, and that port is reachable no other way.

**Verdict. Document it:** `a` is tested first. No other change.

### 4. Four words per instruction is worse code density than subleq's three.

**Against.** 33% more memory per instruction, and with 32-bit words one ES instruction is 16 bytes against 4 for
RV32I (2 for RV32C). Code density is one of the metrics of the study.

**For.** The separate destination removes the destructive minuend: subleq needs extra instructions to copy and
clear temporaries, so the instruction count drops. Whether the total word count drops is a measurable claim.

**Verdict.** No change to the instruction. **Change the thesis:** the claim "fewer words overall" must be backed
by measuring the same programs in subleq, or weakened. Expect ES to lose code density against RISC-V and say so.

### 5. Why `c <= 0` and not `c < 0`?

**Against.** `<= 0` makes "less than" need extra instructions (`ltz` is 3).

**For.** `<= 0` includes equality, so the most common tests (equal, zero, unconditional jump via `Z Z Z d`)
are one instruction. It is the subleq convention, so the literature applies.

**Verdict.** No change.

### 6. Input and output ignore `d`. Is that a wasted operand?

**Against.** Every I/O instruction carries a dead word. Polling loops are "read, test, jump": `d` could make
I/O branch or jump and save an instruction per iteration.

**For.** Ignoring `d` keeps I/O at 5 cycles (the CPU never fetches it) and the decode simple.

**Verdict.** No change now. **Keep the door open in the specification:** `d` of an I/O instruction should hold the
address of the next instruction. esasm already does this, so a later "I/O then go to `d`" variant would run
every existing program unchanged.

**Measured** (variants of `es.sv`, `ge.sh`): jumping to `d` when the value is ≤ 0 costs 870.5 GE for input and
output, 868.5 GE for input only (870 now), because an input then ends in `WRITE` like a subtraction. A taken I/O
costs one more cycle (fetching `d`): 21 cycles on the ECG (21 of its 81 outputs are ≤ 0).

## Self-modifying code

### 7. Is self-modifying code acceptable?

**Against.**
- Code cannot run from ROM or flash, which is how most embedded systems ship.
- A pipelined implementation must catch a write to an instruction that is already being fetched. The macros patch
  the very next instruction, which is the worst case for a pipeline.
- Patched code is harder to analyse and verify, and a stray write can corrupt the program.
- Code that patches itself is not reentrant.

**For.**
- Indirect access by patching is what lets the CPU have no index registers, no address adder beyond `pc`, and
  no addressing modes. That is where the gate count comes from.
- It is the standard technique of the subleq family, and the patching is confined to a few macros (`drd`, `dwt`,
  `ldx`, `stx`, `ljp`, `ivp`, `ovp`), always on the next instruction, so it is easy to find and reason about.
- The target systems (one program, no OS, no protection) have no use for reentrancy or code protection.

**Verdict.** No change to the instruction. **Document in the specification:** code must be in writable memory, and
an implementation must make a write visible to the next instruction fetch (trivial without a pipeline).
**Thesis:** list "no execution from ROM" as a cost of the design.

## I/O and control

### 8. Why escape values at all, and not ordinary memory-mapped I/O?

**Against.** Memory-mapped I/O is the traditional answer, also in the subleq literature (address -1 is the console).
It needs nothing special in the instruction: a device is just an address, so an input can be subtracted, tested
and branched on in one instruction (`PORT x c d`: "read, compare, jump"), `d` is never dead (item 6), and there is
no "is it really one instruction" debate (item 11). The escape also loses address `SENTINEL`, so it does not even
save address space against a one-address device window.

**For.**
- *Memory stays a plain array.* With escapes, the decision is made on an operand *value* as it is fetched, before any
  data access, so RAM never sees an I/O access and needs no address decoder in front of it. With memory-mapped I/O every
  data access (`a`, `b`, `c`, up to three per instruction) must be checked against the device range and the data path
  muxed between RAM and devices. In `es.h` and `esvm` the same holds in software: the escape is three comparisons in the
  decode, not a check on every memory access, which would slow every instruction of the VM.
- *Port space without losing memory.* The port number is a full word, so there are 2^W ports while memory keeps every
  address but one. A device window of N addresses takes N words away from code and data, and choosing N is a
  platform decision that ends up in every binary.
- *I/O is explicit.* An access with side effects (popping a keyboard FIFO, starting a conversion) happens only in an
  instruction that says so. With memory-mapped I/O, a stray pointer or an operand that happens to land in the window
  is a device access, and every instruction touching that address triggers it. The CPU also tells the outside
  world which cycle is I/O (`io` pin), which is what lets the AC701 build stop the clock on exactly those cycles.
- The hardware cost is about the same either way (one all-ones detector on the fetched word against one range decoder
  on the address bus), so gate count does not decide it.

**Cost.** Polling and "read then branch" take two instructions instead of one, and the escape is a special case in
the semantics.

**Verdict.** No change. **Thesis:** give the reasons above (memory is a plain array with no decoder, a full-word port
space, explicit I/O cycles), and state the cost: one extra instruction per input that is tested.

### 9. "No wait or ready signal", but the AC701 build stops the clock to wait for the host.

**Against.** The wait signal was only moved out of the CPU into a clock gate. Any real system with slow devices
needs one or the other.

**For.** The CPU stays a fixed-timing state machine. On a single chip with its devices beside it, answering in the
same cycle is realistic; the AC701 is a development setup whose "devices" are a PC across a USB cable.
Slow devices can also expose a busy flag that the program polls, with no hardware at all.

**Verdict.** No change. **Thesis:** state that slow devices need polling or a stopped clock, and that the board build uses the clock.

### 10. No interrupts.

**Against.** Sensor nodes and implants sleep and wake on events. Polling burns energy.

**For.** Interrupts need state saving, which is the complexity this design removes. Waking can be done by stopping
the clock (or halting) and restarting it from outside. Interrupts could be added without changing the instruction
by forcing `pc` to a vector, but the macros keep temporaries in fixed scratch cells and patch code, so an
interrupt handler would have to save those too.

**Verdict.** No change. **Thesis:** out of scope, with the reason above.

### 11. Is it really one instruction? The escapes are opcodes in disguise.

**Against.** Subtract-and-branch, input, output and halt are four behaviours selected by operand values, so it is
a four-instruction machine.

**For.** There is no opcode field and no decoder; the selection is three equality comparisons against a constant.
Subleq machines in the literature also give special meaning to addresses (memory-mapped I/O), which is the same idea
in a different place.

**Verdict.** **Thesis wording:** "one instruction, with I/O and halt selected by an escape value in an operand". Do not oversell.

## Arithmetic

### 12. Exact comparisons cost 10 to 11 instructions.

**Against.** `jlt`, `jle`, `jge`, `jgt` are large because `a - b` can overflow, and they dominate loops.

**For.** When the range is known (loop counters, array indexes) `sub` and `lez` do it in 2 instructions. The exact
macros are the safe default, not the only option.

**Verdict.** No change to the instruction. Done in esasm: `sbl a b c @l` is the bare instruction, a subtraction
and its test in 1 instruction, for operands the programmer knows cannot overflow (the ECG program uses it throughout).

### 13. No bitwise operations, shifts or multiplication.

**Against.** `and`, `lor`, `xor` and `shr` loop over every bit of the word, so one of them runs hundreds of ES
instructions, and multiplication loops over the bits of a factor. CRCs, cryptography and DSP (the planned FFT) are dominated by these.

**For.** That is the cost of having one instruction, and the benchmark should show it honestly. Where it matters, a
multiplier or bitwise unit can be an I/O device (write operands to ports, read the result) without touching the instruction.

**Verdict.** No change to the instruction. **Benchmark rule:** any accelerator used by ES is counted in its gate count,
and the RISC-V cores are compared without the M extension (or both with a multiplier).

### 14. Binaries depend on the word size, and on the host's byte order.

**Against.** A 16-bit and a 32-bit `.es` are different files with nothing in them saying which is which (except the
header word `W`). esasm writes words in host byte order, so a big-endian host produces a different file.

**For.** Sources are portable; the word size is a property of the machine, like for any CPU.

**Verdict. Change:** define `.es` files as little-endian (all current hosts, `io.sv` and `eshost.py` already assume it)
and make esasm write little-endian explicitly. Word size: no change.

### 15. Addresses beyond the RAM.

**Against.** The 32-bit board has 64K words of RAM, and the hardware uses only the low 16 address bits, so address
65536 silently aliases address 0. `pc` running past the end wraps around.

**For.** The same as most microcontrollers without an MPU, and free in hardware.

**Verdict.** **Document it** with item 2: accesses outside the memory are undefined.

## Claims of the project

### 16. "Efficiency": an instruction makes up to 7 memory accesses.

**Against.** Memory accesses cost more energy than logic. A CPU that saves decoder gates but reads memory 6 to 7 times
per instruction may use more energy per task than a RISC core that reads it once or twice.

**For.** That is exactly what the energy measurement decides. The memory in the target systems is small and close.

**Verdict.** **README and thesis:** state efficiency as a hypothesis to be measured, and report **energy per task including the memory accesses**.

### 17. "Parallelism": many small cores need memory bandwidth.

**Against.** Every instruction is memory-bound, so cores that share a memory slow each other down; only cores with
their own memory scale.

**For.** Small cores each with a small local memory is the intended arrangement.

**Verdict.** **README:** qualify the claim: arrays of cores each with a local memory.

### 18. Excluding RAM from the gate count favours ES.

**Against.** ES moves state into memory: no registers (constants and scratch cells are RAM), lower code density, and
code that must be in RAM. Counting only the CPU hides that cost. The same applies to SERV, whose register file is a RAM.

**For.** RAM is technology-dependent and shared by every option; including it mixes the CPU comparison with memory design.

**Verdict.** **Benchmark rule:** report the CPU gates *and* the memory each program needs (code + data in bits), for every
design, and treat register files the same way for all cores (counted for all or for none).

### 19. The FSM comparison is per program.

**Against.** An FSM is built for one program, ES runs any program; comparing one FSM to one CPU understates the
flexibility gap, or, if the FSM is tiny, makes ES look large.

**For.** That trade-off is the thesis. Show it directly: one ES core (fixed gates) against one FSM per program (gates per program).

**Verdict.** **Benchmark rule:** report the FSM gates per program and summed over the benchmark set.

## Programming model

### 20. No stack and no reentrancy.

**Against.** `sjp` / `ljp` calls do not nest, the macros clobber shared scratch cells, so recursion needs a software
stack and nothing is reentrant.

**For.** `examples/function.esasm` builds a call stack with `alloc`, `drd` and `dwt`; the target programs are
single-threaded control loops.

**Verdict.** No change.

## Conclusion

The instruction set does not need to change. The specification, the tools, the thesis wording and the benchmark
rules have been updated (the specification in the thesis and `es.h`, the rules in the thesis methodology).
What remains:

1. README: state efficiency and parallelism as hypotheses (arrays of cores each with a local memory) (16, 17).
2. Measure energy per task, including the memory accesses (16).
3. Measure code size against subleq on the same programs (4).
4. Report FSM gates per program and summed over a set of benchmarks, once there is more than one (19).
