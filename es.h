// es.h  Evolved Subleq
//
//   a b c d      c = a - b ;  if (c <= 0) goto d ; else pc += 4
//
//   a == SENT : input.   mem[c] = in(b).      a is tested first.
//   b == SENT : output.  out(c, mem[a]).
//   d == SENT : halt, only on a taken branch (c <= 0) of a normal instruction. The write to c happens first.
//
// I/O goes on with the next instruction; its d must hold that address (pc + 4).
// The embedder supplies the I/O as two functions, passed to ES_run.
// c == SENT, or any address outside the memory, is undefined (ES_ENABLE_SAFER stops on it).
// Specification: README.md. Ports: esvm/IO.md.

#ifndef ES_H_
#define ES_H_

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <inttypes.h>

#ifndef ES_DEF
#ifdef ES_STATIC
#define ES_DEF static inline
#else
#define ES_DEF extern
#endif
#endif

#ifndef ES_WORD_SIZE
#define ES_WORD_SIZE 32
#endif

#if ES_WORD_SIZE == 16
#define ES_SWORD int16_t
#define ES_UWORD uint16_t
#define ES_UWORD_MAX UINT16_MAX
#define ES_SWORD_MIN INT16_MIN
#define ES_SWORD_MAX INT16_MAX
#define ES_SWORD_FMT PRId16
#define ES_UWORD_FMT PRIu16
#elif ES_WORD_SIZE == 32
#define ES_SWORD int32_t
#define ES_UWORD uint32_t
#define ES_UWORD_MAX UINT32_MAX
#define ES_SWORD_MIN INT32_MIN
#define ES_SWORD_MAX INT32_MAX
#define ES_SWORD_FMT PRId32
#define ES_UWORD_FMT PRIu32
#else
#error "UNSUPPORTED ES_WORD_SIZE"
#endif

#define ES_SENTINEL ES_UWORD_MAX

typedef ES_SWORD (*ES_Input)(ES_UWORD port);
typedef void (*ES_Output)(ES_UWORD port, ES_SWORD data);

ES_DEF bool ES_run(ES_UWORD* pc, ES_SWORD* memory, size_t memory_len, ES_Input input, ES_Output output);

#ifdef ES_IMPLEMENTATION

#ifdef ES_ENABLE_SAFER
#define ES_CHECK(cond) do { if (!(cond)) return false; } while (0)
#else
#define ES_CHECK(cond) do { (void)memory_len; } while (0)
#endif

ES_DEF bool ES_run(ES_UWORD* pc, ES_SWORD* memory, size_t memory_len, ES_Input input, ES_Output output) {
    ES_UWORD p = *pc;
    ES_CHECK((size_t)p + 3 < memory_len);
    ES_UWORD a = (ES_UWORD)memory[p];
    ES_UWORD b = (ES_UWORD)memory[p + 1];
    ES_UWORD c = (ES_UWORD)memory[p + 2];
    ES_UWORD d = (ES_UWORD)memory[p + 3];
    if (a == ES_SENTINEL) { ES_CHECK(c < memory_len); memory[c] = input(b); } 
    else if (b == ES_SENTINEL) { ES_CHECK(a < memory_len); output(c, memory[a]); } 
    else {
        ES_CHECK(a < memory_len && b < memory_len && c < memory_len);
        memory[c] = (ES_SWORD)((ES_UWORD)memory[a] - (ES_UWORD)memory[b]);
        if (memory[c] <= 0) { if (d == ES_SENTINEL) return false; *pc = d; return true; }
    }
    *pc = p + 4;
    return true;
}

#undef ES_CHECK

#endif // ES_IMPLEMENTATION
#endif // ES_H_
