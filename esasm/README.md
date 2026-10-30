# esasm

Assembler for ES

```
source --> esasm (3 passes: data and literals, labels, code) --> raw binary, loaded at address 0
```

```
esasm input.esasm output.bin [-d]        # -d prints debug
```

Memory image:

```
0..3    Z Z Z entry              first instruction: jump to the code
4 5 6   Z = 0, M = -1, O = 1     constants the macros use
7..10   P Q R S                  scratch
11      data, then code
```

```
.data
decl a, b              ; variables
def  n 10              ; variable with a value
arr  t 1, 2, 3         ; array: t holds the address of element 0
alloc buf 64           ; zeroed array
.text
$loop                  ; label
    add a b a          ; c = a + b
    dec n
    jgz n @loop        ; @ uses a label
    osp a 2            ; out(port 2, a)
    hlt
```

A number used as an operand becomes a shared constant cell.

| instruction | does | ES instructions |
|---|---|---|
| `add sub a b c` | `c = a + b`, `c = a - b` | 2, 1 |
| `mul div mod a b c` | `c = a * b`, `a / b`, `a % b` (loops; put the smaller factor first in `mul`; `div`/`mod` by 0 hangs) | loop |
| `neg a b`, `mov a b` | `b = -a`, `b = a` | 1 |
| `zer inc dec a` | `a = 0`, `a++`, `a--` | 1 |
| `jmp @l`, `jle jlz jge jgz jez a @l` | jump if `a` is `<= 0`, `< 0`, `>= 0`, `> 0`, `== 0` | 1 (`jez`: 2) |
| `sjp @l v`, `ljp v` | `v` = address of a label, jump to the address in `v` | 1, 2 |
| `adr a b` | `b` = address of `a` | 1 |
| `drd p v`, `dwt v p` | `v = mem[p]`, `mem[p] = v` (`p` holds an address) | 2 |
| `isp port dst`, `osp src port` | input and output, literal port | 1 |
| `ivp portvar dst`, `ovp src portvar` | input and output, port taken from a variable | 2 |
| `hlt` | halt | 1 |
