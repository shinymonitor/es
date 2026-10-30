// es4.h  Evolved Subleq, 4-operand ("S4X")
//
//   a b c d      c = a - b ;  if (c <= 0) goto d ; else pc += 4
//
//   a == SENT : input.   mem[c] = in(b).
//   b == SENT : output.  out(c, mem[a]).
//   d == SENT : halt, only on a taken branch (c <= 0) of a normal instruction. The write to c happens first.

#ifndef ES4_H_
#define ES4_H_

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#define ES_DEF static inline

#ifndef ES_WORD_SIZE
#define ES_WORD_SIZE 32
#endif

#if ES_WORD_SIZE == 16
#define ES_SWORD int16_t
#define ES_UWORD uint16_t
#define ES_UWORD_MAX UINT16_MAX
#elif ES_WORD_SIZE == 32
#define ES_SWORD int32_t
#define ES_UWORD uint32_t
#define ES_UWORD_MAX UINT32_MAX
#else
#error "UNSUPPORTED ES_WORD_SIZE"
#endif

#define ES_SENTINEL ES_UWORD_MAX

ES_DEF bool ES_run(ES_UWORD* pc, ES_SWORD* memory, size_t memory_len);
ES_DEF ES_SWORD ES_input(ES_UWORD port);
ES_DEF void ES_output(ES_UWORD port, ES_SWORD data);

#ifdef ES_IMPLEMENTATION

#ifdef ES_ENABLE_SAFER
#define ES_CHECK(cond) do { if (!(cond)) return false; } while (0)
#else
#define ES_CHECK(cond) do { (void)memory_len; } while (0)
#endif

ES_DEF bool ES_run(ES_UWORD* pc, ES_SWORD* memory, size_t memory_len) {
    ES_UWORD p = *pc;
    
    ES_CHECK((size_t)p + 3 < memory_len);

    ES_UWORD a = (ES_UWORD)memory[p];
    ES_UWORD b = (ES_UWORD)memory[p + 1];
    ES_UWORD c = (ES_UWORD)memory[p + 2];
    ES_UWORD d = (ES_UWORD)memory[p + 3];

    if (a == ES_SENTINEL) {
        ES_CHECK(c < memory_len);
        memory[c] = ES_input(b);
    } 
    else if (b == ES_SENTINEL) {
        ES_CHECK(a < memory_len);
        ES_output(c, memory[a]);
    } 
    else {
        ES_CHECK(a < memory_len && b < memory_len && c < memory_len);
        memory[c] = memory[a] - memory[b];
        if (memory[c] <= 0) {
            if (d == ES_SENTINEL) return false;
            *pc = d; return true;
        }
    }
    *pc = p + 4;
    return true;
}

#ifdef ES_NO_IO
ES_DEF ES_SWORD ES_input(ES_UWORD port) { (void)port; return 0; }
ES_DEF void ES_output(ES_UWORD port, ES_SWORD data) { (void)port; (void)data; }
#endif

#endif // ES_IMPLEMENTATION
#endif // ES4_H_
