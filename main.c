// Header files:
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "asd.h"

// // Source files:
#include "common_util.c"
#include "lexer.c"
#include "parser.c"
#include "analyzer.c"
#include "codegen.c"

static char* read_source(const char* path) {
    FILE* in = fopen(path, "rb");
    if (!in) {
        perror(path);
        exit(EXIT_FAILURE);
    }
    if (fseek(in, 0, SEEK_END) != 0) {
        perror(path);
        exit(EXIT_FAILURE);
    }
    long size = ftell(in);
    if (size < 0 || fseek(in, 0, SEEK_SET) != 0) {
        perror(path);
        exit(EXIT_FAILURE);
    }
    char* src = malloc((size_t)size + 1);
    if (!src || fread(src, 1, size, in) != (size_t)size) {
        fprintf(stderr, "Unable to read %s\n", path);
        exit(EXIT_FAILURE);
    }
    fclose(in);
    src[size] = '\0';
    return src;
}

int main(int argc, char** argv) {
    if (argc != 2 && !(argc == 4 && strcmp(argv[2], "-o") == 0)) {
        fprintf(stderr, "Usage: %s input.asd [-o output.s]\n", argv[0]);
        return EXIT_FAILURE;
    }
    char* src = read_source(argv[1]);
    Token_Array tokens = lex(src);
    Decl_PArray decls = parse(tokens);
    analyze_program(decls);
    codegen();

    FILE* out = argc == 4 ? fopen(argv[3], "wb") : stdout;
    if (!out) {
        perror(argv[3]);
        return EXIT_FAILURE;
    }
    size_t written = fwrite(asm_code.items, 1, asm_code.count, out);
    if (fclose(out) != 0 || written != (size_t)asm_code.count) {
        fprintf(stderr, "Unable to write assembly\n");
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
