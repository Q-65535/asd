#include<stdio.h>
#include<stdlib.h>
#include<stdbool.h>
#include <stdarg.h>
#include "asd.h"

String_Builder asm_code = {0};

bool sb_add(String_Builder* arr, char item) {
    if (arr->count == arr->capacity) grow_array(arr, sizeof(item));
    arr->items[arr->count] = item;
    arr->count += 1;
    return true;
}

void sb_grow(String_Builder* sb, int required_capacity) {
    int enlarged_capacity = required_capacity * 2;
    void* data = realloc(sb->items, enlarged_capacity * sizeof(sb->items[0]));
    if (data == NULL) {
        printf("Unable to realloc when trying to enlarge the pointer array.\n");
    }

    sb->items = data;
    sb->capacity = enlarged_capacity;
}

bool sb_appendv(String_Builder* sb, const char* fmt, va_list args) {
    va_list copy;
    va_copy(copy, args);
    int len = vsnprintf(NULL, 0, fmt, copy);
    va_end(copy);

    int required_minimum_capacity = sb->count + len + 1; // +1 for the trailing '\0'.
    if (required_minimum_capacity > sb->capacity) {
        sb_grow(sb, required_minimum_capacity);
    }

    int written = vsnprintf(&sb->items[sb->count], sb->capacity - sb->count, fmt, args);
    sb->count += written;

    return true;
}

bool sb_append(String_Builder* sb, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    bool result = sb_appendv(sb, fmt, args);
    va_end(args);
    return result;
}

void emit(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    sb_appendv(&asm_code, fmt, args);
    va_end(args);

    sb_add(&asm_code, '\n');
}

void emit_data(Data* data) {
    emit("%.*s:" data->name.size, data->name.text);
    if (!data->is_initialized) {
        for (int i = 0; i < data->ty->size; i++) {
            emit("    .byte  0");
        }
    } else {
        if (data->value.kind == num_) {
            emit("    .word  %d", data->value.num);
        } else if (data->value.kind == symbol_) {
            emit("    .word  %.*s", data->value.addr_symbol.size, data->value.addr_symbol.text);
        }
    }
}

void emit_func(Func* func) {
    emit(".global %.*s" func->name.size, func->name.text);
    emit(".type %.*s %%function" data->name.size, data->name.text);
    emit(".thumb_func");
    emit("%.s", func->name.size, func->name.text);

    // @TODO: Handle parameters.
    // @TODO: Generate instructions in body.
}

void codegen() {
    emit(".syntax unified");
    emit(".cpu cortex-m3");
    emit(".thumb");

    emit(".section .data");
    emit(".balign 4");
    for (int i = 0; i < program.data_arr.count; i++) {
        emit_data(program.data_arr.items[i]);
    }

    emit(".section .text");
    for (int i = 0; i < program.func_arr.count; i++) {
        emit_func(program.func_arr.items[i]);
    }
}
