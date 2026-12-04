// esrun.c  headless ES runner for benchmarks: prints port 2 (debug number) and 1 (console), counts instructions.
//
//   esrun program.es           output on stdout, the instruction count on stderr
//
// Every other port reads 0 and ignores writes, so only console programs run here (esvm opens a window).

#include <stdio.h>
#include <stdlib.h>

#define ES_IMPLEMENTATION
#define ES_ENABLE_SAFER
#include "../../../es.h"

static ES_SWORD input(ES_UWORD port) { (void)port; return 0; }
static void output(ES_UWORD port, ES_SWORD data) {
    if (port == 2) printf("%"ES_SWORD_FMT"\n", data);
    else if (port == 1) putchar((int)data);
}

int main(int argc, char** argv) {
    if (argc != 2) { fprintf(stderr, "usage: %s program.es\n", argv[0]); return 1; }
    FILE* f = fopen(argv[1], "rb");
    if (!f) { perror(argv[1]); return 1; }
    size_t cap = 1024, len = 0;
    ES_SWORD* mem = malloc(cap * sizeof(*mem));
    unsigned char b[sizeof(ES_SWORD)];
    while (mem && fread(b, 1, sizeof(b), f) == sizeof(b)) {             // little-endian words
        ES_UWORD w = 0;
        for (size_t i = 0; i < sizeof(b); i++) w |= (ES_UWORD)b[i] << (8 * i);
        if (len == cap) mem = realloc(mem, (cap *= 2) * sizeof(*mem));
        if (mem) mem[len++] = (ES_SWORD)w;
    }
    fclose(f);
    if (!mem) { fprintf(stderr, "out of memory\n"); return 1; }

    ES_UWORD pc = 0;
    unsigned long long count = 0;
    while (ES_run(&pc, mem, len, input, output)) count++;
    count++;                                                            // the halting instruction
    fflush(stdout);
    fprintf(stderr, "%llu instructions, %zu words\n", count, len);
    free(mem);
    return 0;
}
