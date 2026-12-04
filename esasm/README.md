# esasm

Assembler for ES

```
source --> esasm (2 passes: data, literals and labels, then code) --> raw binary, loaded at address 0
```

```
esasm input.esasm output.es [-d]        # -d prints every pass and the final image
```

## Memory image

```
0..3     Z Z Z entry              first instruction: jump to the code
4        Z = 0
5        M = -1
6        O = 1
7        W = 1 - word size        loop counter start for bitwise macros
8..13    P Q R S T U              scratch, clobbered by the macros
14       data, number literals and address cells, then code
```

## Syntax

```
; comment until the end of the line

.data
decl a, b              ; variables, zero
var  n 10              ; variable with a value (signed, decimal)
var  h @handler        ; variable holding the address of a label
arr  t 1, -2, @l       ; array: t holds the address of element 0
alloc buf 64           ; zeroed array of 64 words, buf holds the address of element 0
port DEBUG 2           ; a name for port 2 (no memory), usable wherever a port number is

.text
$loop                  ; label
    add a b a          ; a = a + b
    dec n
    gtz n @loop        ; @ uses a label
    osp a DEBUG        ; out(port 2, a): debug number output, esvm/IO.md
    hlt
```

- `.data` and `.text` can appear any number of times and in any order; all data is placed before all code.
- Numbers are decimal, hex (`0x1F`) or binary (`0b1010`), with an optional `-` and `_` as a digit separator (`1_000`). Data values must fit a signed word; port numbers are unsigned.
- A number used as an operand becomes a constant cell shared by every use of the same spelling.
- Identifiers are `[A-Za-z_][A-Za-z0-9_]*` and cannot be a keyword. Variables, labels and ports have separate namespaces.
- Labels can be used before they are defined.

## Instructions

Operands: `a b c` are variables; where noted, a number is also accepted. `@l` is a label. `port` is a port number or a name declared with `port`.
Count is the number of ES instructions emitted.

### Arithmetic

| instruction | does | count |
|---|---|---|
| `zer a`, `inc a`, `dec a` | `a = 0`, `a++`, `a--` | 1 |
| `mov a b` | `b = a` | 1 |
| `neg a b` | `b = -a` | 1 |
| `abs a b` | `b = abs(a)`, the most negative value stays itself | 3 |
| `add a b c`, `sub a b c` | `c = a + b`, `c = a - b` (wrap around) | 2, 1 |
| `mul a b c` | `c = a * b` (wraps), loops over the bits of `a`: put the smaller non-negative factor first | 19 |
| `div a b c`, `mod a b c` | `c = a / b`, `c = a % b`, like C: rounds toward zero, the remainder has the sign of `a`. Division by 0 does not hang but gives a meaningless result | 37, 36 |
| `min a b c`, `max a b c` | `c = min(a, b)`, `c = max(a, b)`, exact over the whole range | 13 |
| `swp a b` | exchange `a` and `b` (variables only) | 3 |

`a` and `b` accept numbers, `c` must be a variable. `c` may be the same variable as `a` or `b`.

### Bitwise

| instruction | does | count |
|---|---|---|
| `not a b` | `b = ~a` | 1 |
| `and a b c`, `lor a b c`, `xor a b c` | `c = a & b`, `a \| b`, `a ^ b` (loop over every bit) | 20, 19, 22 |
| `shl a n c` | `c = a << n`; `n <= 0` leaves `a` unchanged, `n >= word size` gives 0 | 9 |
| `shr a n c` | `c = a >> n`, logical (fills with zeros); same rules for `n` | 17 |

### Jumps

| instruction | does | count |
|---|---|---|
| `jmp @l` | jump | 1 |
| `jlt jle jeq jne jge jgt a b @l` | jump if `a <, <=, ==, !=, >=, > b`, exact over the whole range (no overflow) | 11, 10, 3, 3, 10, 11 |
| `ltz lez eqz gez gtz a @l` | jump if `a <, <=, ==, >=, > 0` | 3, 1, 2, 3, 2 |
| `sjp @l v` | `v` = address of label `l` | 1 |
| `ljp v` | jump to the address in `v` | 2 |
| `cal @l r` | call: `r` = the address after the `cal`, jump to `l`; return with `ljp r` | 2 |
| `sbl a b c @l` | the ES instruction itself: `c = a - b`, jump if `c <= 0` (wraps around like `sub`) | 1 |

`jlt`..`jgt` accept numbers for `a` and `b`. Prefer `lez` and the other zero tests when comparing against 0: they are much shorter.
`sbl` is a subtraction and its test in one instruction, for code where the values are far from the word limits
(`sbl i 1 i @l`: `i--`, jump if `i <= 0`). `cal` needs no label at the call site: the return address is a word of
the `cal` itself. With a negated return address `sbl` is also a one-instruction call:
`sbl 0 back ret @f` stores `-back` (`var back @l`) in `ret` and always jumps, and `f` returns with `neg ret t` and
`ljp t` (`eshw/research/ecg/ecg.esasm`).

### Memory

| instruction | does | count |
|---|---|---|
| `adr a b` | `b` = address of the cell of `a` | 1 |
| `drd p v` | `v = mem[p]` (`p` holds an address, a number is an absolute address) | 2 |
| `dwt v p` | `mem[p] = v` (`v` accepts a number) | 2 |
| `ldx base i v` | `v = mem[base + i]` (`base` holds an address, `i` accepts a number) | 4 |
| `stx v base i` | `mem[base + i] = v` (`v` and `i` accept numbers) | 4 |

### IO

| instruction | does | count |
|---|---|---|
| `isp port v` | `v = in(port)` | 1 |
| `osp v port` | `out(port, v)` (`v` accepts a number) | 1 |
| `ivp pv v` | `v = in(pv)`, port taken from a variable | 2 |
| `ovp v pv` | `out(pv, v)`, port taken from a variable | 2 |
| `hlt` | halt | 1 |
