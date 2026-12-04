#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define ESASM_IMPLEMENTATION
#include "esasm.h"

typedef struct { uint8_t* bytes; size_t bytes_count; } FileBytes;
static inline bool read_entire_file(const char* file_path, FileBytes* file_bytes) {
    FILE* file_handle = fopen(file_path, "rb");
    if (file_handle == NULL) return false;
    if (fseek(file_handle, 0, SEEK_END) != 0) { fclose(file_handle); return false; }
    int64_t file_size = ftell(file_handle);
    if (file_size < 0) { fclose(file_handle); return false; }
    if (file_size == 0) { file_bytes->bytes_count = 0; fclose(file_handle); return true; }
    if (fseek(file_handle, 0, SEEK_SET) != 0) { fclose(file_handle); return false; }
    file_bytes->bytes = (uint8_t*)realloc(file_bytes->bytes, (size_t)file_size);
    if (!file_bytes->bytes) { fclose(file_handle); return false; }
    file_bytes->bytes_count = fread(file_bytes->bytes, 1, (size_t)file_size, file_handle);
    bool ok = !ferror(file_handle);
    fclose(file_handle);
    return ok;
}

static inline bool write_binary(const char* file_path, ES_UWORD* binary, size_t binary_count) {
    FILE* file = fopen(file_path, "wb");
    if (file == NULL) return false;
    size_t written = 0;
    for (; written < binary_count; written++) {
        unsigned char bytes[sizeof(ES_UWORD)];
        for (size_t i = 0; i < sizeof(ES_UWORD); i++) bytes[i] = (unsigned char)(binary[written] >> (8 * i));
        if (fwrite(bytes, 1, sizeof(bytes), file) != sizeof(bytes)) break;
    }
    fclose(file);
    return written == binary_count;
}

int main(int argc, char** argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <input.esasm> <output.bin> [-d]\n", argv[0]); return 1; }
    bool debug_mode = (argc > 3 && strcmp(argv[3], "-d") == 0);
    FileBytes source_file = {0};
    if (!read_entire_file(argv[1], &source_file)) { fprintf(stderr, "error: could not read '%s'\n", argv[1]); return 1; }
    ESASM_Binary binary = {0};
    bool assembled = ESASM_assemble(argv[1], (char*)source_file.bytes, source_file.bytes_count, &binary, debug_mode);
    free(source_file.bytes);
    if (!assembled) return 1;
    bool ok = write_binary(argv[2], binary.words, binary.count);
    if (!ok) fprintf(stderr, "error: could not write '%s'\n", argv[2]);
    ESASM_binary_free(&binary);
    return ok ? 0 : 1;
}
