<div align="center">
    <img src="assets/LOGO.png", width="200"/>
    <h1>ES</h1>
</div>

ES (Evolved Subleq) is a subleq-family OISC computer that fixes destructive minuend and adhoc IO of subleq.

|   |   |
|---|---|
| **es** | the "instruction set" and emulator |
| **esasm** | assembler |
| **esvm** | runtime for desktop |
| **eshw** | SystemVerilog implementation |

## es

```
a b c d        c = a - b ; if (c <= 0) goto d ; else pc += 4
```

The max word (eg. `0xFFFF` for 16 bit) (SENTINEL) in an operand is an escape:

| operand | meaning |
|---|---|
| `a == SENTINEL` | input: `mem[c] = in(port b)`, then the next instruction |
| `b == SENTINEL` | output: `out(port c, mem[a])`, then the next instruction |
| `d == SENTINEL` | halt, when the branch is taken (the write to `c` still happens) |

Each escape sits on the operand its operation does not use: input has no minuend, output no subtrahend, halt no target.

### Specification

- Memory is an array of words, addressed from 0. Execution starts at 0. Words are signed two's complement;
  subtraction wraps around.
- `a` is tested before `b`: with both equal to `SENTINEL` the instruction is an input from port `SENTINEL`.
- `d` of an input or output is not used, but must hold the address of the next instruction (`pc + 4`).
  esasm always writes it, so a later variant that jumps to `d` after I/O runs every program unchanged.
- `c == SENTINEL`, and any address outside the memory (an operand, `c`, or `pc` running past the end), is undefined.
  esasm never produces it; `es.h` with `ES_ENABLE_SAFER` stops on it; `eshw` wraps it to its RAM size.
- Code must be in writable memory, and a write must be visible to the next instruction fetch: indirect access works
  by rewriting operands of the following instruction (self-modifying code).
- Ports are a separate space of `SENTINEL` + 1 words. What they do is the I/O standard, [esvm/IO.md](esvm/IO.md):
  port 0 (device query) and port 1 (console) are on every machine, the rest is optional and can be detected.
- `.es` files are the memory image from address 0, one word after another, each word little-endian, with the
  word size of the machine (16 or 32 bit). Nothing in the file says the word size.

### Why OISC:

- **Simplicity**: 
    The instruction set architecture (ISA) consists of a single instruction. 
    This allows for an extremely simple CPU design with a minimal transistor count, making it viable for microscopic applications or embedded environments with severe constraints.
- **Efficiency**: 
    Modern CPUs spend significant power, die space and cycles on instruction decoding, branch prediction, call stacks, and out-of-order execution logic. 
    The logic gates saved can be used to minimize the chip size.
- **Resilience**: 
    The simplicity and self-contained nature of OISC systems make them ideal candidates for "apocalypse machines" or fantasy consoles, where hardware must be understandable, reproducible, and durable.
- **Parallelism and Pipelining**: 
    Because the core is incredibly small, a single chip can host a massive array of cores and pipelining is easy to implement and predict.

### Improvements:

- **Separate destination**:
    `c = a - b` instead of subleq's `b -= a`. The price is 4 words per instruction instead of 3 but makes up for it with fewer instructions overall and thus faster execution.
- **Escapes instead of memory-mapped IO**: 
    IO has its own address space, so all of RAM stays usable and no address decoding is needed. The price is only one unusable address.


`es.h` is the reference. 
`ES_run(&pc, memory, len, input, output)` executes one instruction and returns false on halt. 
The embedder supplies the I/O as two functions, `ES_SWORD input(ES_UWORD port)` and `void output(ES_UWORD port, ES_SWORD data)`
(stb style: define `ES_IMPLEMENTATION` in one file; `ES_STATIC` makes the functions `static inline`). 
With `ES_ENABLE_SAFER`, an out-of-range access also stops the run.
