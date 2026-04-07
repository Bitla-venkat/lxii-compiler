#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.h"
#include "codegen.h"

char *read_file(const char *filename) {
    FILE *f = fopen(filename, "rb");
    if (!f) {
        perror("fopen");
        exit(1);
    }
    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = malloc(len + 1);
    fread(buf, 1, len, f);
    buf[len] = '\0';
    fclose(f);
    return buf;
}

int main(int argc, char **argv) {
    if (argc != 4 || (strcmp(argv[2], "-o") != 0)) {
        fprintf(stderr, "Usage: %s <input.c> -o <output.s>\n", argv[0]);
        return 1;
    }
    
    char *input_file = argv[1];
    char *output_file = argv[3];
    
    char *source = read_file(input_file);
    
    ASTNode *ast = parse(source);
    
    FILE *out = fopen(output_file, "w");
    if (!out) {
        perror("fopen output");
        exit(1);
    }
    
    codegen(ast, out);
    
    fclose(out);
    free(source);
    return 0;
}
