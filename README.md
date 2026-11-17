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
| `a == SENTINEL` | input: `mem[c] = in(port b)`. `d` is ignored |
| `b == SENTINEL` | output: `out(port c, mem[a])`. `d` is ignored |
| `d == SENTINEL` | halt, when the branch is taken (the write to `c` still happens) |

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
`ES_run(&pc, memory, len)` executes one instruction and returns false on halt. 
The embedder supplies `ES_input` and `ES_output`. 
With `ES_ENABLE_SAFER`, an out-of-range access also stops the run.
