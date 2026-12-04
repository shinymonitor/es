#include <stdio.h>
#include <stdlib.h>

#define ES_IMPLEMENTATION
#include "../es.h"

#define ESVM_IMPLEMENTATION
#include "esvm.h"

int main(int argc, char **argv) {
    if (argc < 2) {fprintf(stderr, "Usage: %s <program.es> [storage file]\n", argv[0]); return 1;}
    FILE* program_file = fopen(argv[1], "rb");
    if (!program_file) {perror("fopen"); return 1;}
    if (fseek(program_file, 0, SEEK_END) != 0) { perror("fseek"); fclose(program_file); return 1; }
    long program_file_size = ftell(program_file);
    if (program_file_size < 0) { perror("ftell"); fclose(program_file); return 1; }
    if (program_file_size % sizeof(ES_SWORD) != 0) { fprintf(stderr, "Invalid binary size\n"); fclose(program_file); return 1; }
    size_t word_count = (size_t)(program_file_size / sizeof(ES_SWORD));
    if (word_count > ES_UWORD_MAX) { fprintf(stderr, "Program too large\n"); fclose(program_file); return 1; }
    ES_UWORD memory_len = (ES_UWORD)word_count;
    rewind(program_file);
    ES_SWORD* memory = (ES_SWORD*)malloc(memory_len * sizeof(ES_SWORD));
    if (!memory) { perror("malloc"); fclose(program_file); return 1; }
    size_t word_read_count = 0;
    for (; word_read_count < memory_len; word_read_count++) {
        uint8_t program_file_bytes[sizeof(ES_SWORD)];
        if (fread(program_file_bytes, 1, sizeof(program_file_bytes), program_file) != sizeof(program_file_bytes)) break;
        ES_UWORD word = 0;
        for (size_t i = 0; i < sizeof(program_file_bytes); i++) word |= (ES_UWORD)((ES_UWORD)program_file_bytes[i] << (8 * i));
        memory[word_read_count] = (ES_SWORD)word;
    }
    fclose(program_file);
    if (word_read_count != memory_len) { fprintf(stderr, "Failed to read binary program\n"); free(memory); return 1; }

    if (!ESVM_init(argc > 2 ? argv[2] : NULL)) { fprintf(stderr, "ESVM init failed\n"); ESVM_cleanup(); free(memory); return 1; }

    #ifdef ESVM_GET_IPS
        clock_t start = clock();
        size_t exec_count = 0;
    #endif

    printf("PROGRAM SIZE: %"ES_UWORD_FMT"\n\n", memory_len);

    ES_UWORD pc = 0;
    while (ES_run(&pc, memory, memory_len, ESVM_input, ESVM_output)) {
        #ifdef ESVM_GET_IPS
            ++exec_count;
        #endif
    }

    #ifdef ESVM_GET_IPS
        double clocks = (((double)(clock() - start))/CLOCKS_PER_SEC);
        printf("\n%zu MIPS\n", (size_t)((((double)exec_count)/clocks)/1000000));
    #endif

    ESVM_cleanup();
    free(memory);

    return 0;
}
