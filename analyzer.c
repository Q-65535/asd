#include<stdio.h>
#include<stdlib.h>
#include<stdbool.h>
#include <stdarg.h>
#include "asd.h"


bool pointer_array_add(Pointer_Array* arr, void* p) {
    if (arr->count == arr->capacity) {
        int enlarged_capacity = (arr->capacity+1)*2;
        void* data = realloc(arr->pointers, enlarged_capacity * sizeof(*arr->pointers));
        if (data == NULL) {
            printf("Unable to realloc when trying to enlarge the pointer array.\n");
            return false;
        }
        arr->pointers = data;
        arr->pointers[arr->count] = p;
        arr->count += 1;
        arr->capacity = enlarged_capacity;
    } else {
        arr->pointers[arr->count] = p;
        arr->count += 1;
    }
    return true;
}

_Noreturn void report_semantic_error(Location loc, const char* fmt, ...) {
    fprintf(stderr, "%d:%d: Semantic error: ", loc.start_row+1, loc.start_col+1);
    va_list args;
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
    fprintf(stderr, "\n");
    exit(EXIT_FAILURE);
}

typedef struct {
    Type* cur_return_type;
    int cur_offset;
} Analyzer;

void analyze(Ast_Array asts) {
    Analyzer a = {0};
    for (int i = 0; i < asts.count; i++) {
        Ast* cur_decl = asts[i];
        Decl decl = cur_decl->content.decl;
        if (decl.type_info->kind == func_) {
            Func f = analyze_func(decl);

            Func_Type func_type = decl.type_info->content.func_type;
            Pointers_Array params = analyze_params(&a, func_type.params);
            a.cur_return_type = analyze_type(&a, func_type.return_type);
            analyze_block(&a, cur_decl.value);
            Ast* body = cur_decl.value;

        } else {
            printf("not supported yet!\n");
        }
    }
}