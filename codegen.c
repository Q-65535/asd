#include<stdio.h>
#include<stdlib.h>
#include<stdbool.h>
#include <stdarg.h>
#include "asd.h"

static int unique_label_index = 0;

int next_unique_label_index(void) {
    return unique_label_index++;
}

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
        exit(1);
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

    sb_append(&asm_code, "\n");
}

void emit_data(Data* data) {
    emit(".global %.*s", data->name.size, data->name.text);
    emit(".balign %d", data->ty->align);
    emit("%.*s:", data->name.size, data->name.text);
    if (!data->is_initialized) {
        emit("    .zero %d", data->ty->size);
    } else {
        if (data->value.kind == num_) {
            switch (data->ty->size) {
                case 1:
                    emit("    .byte %d", data->value.num);
                    break;
                case 2:
                    emit("    .hword %d", data->value.num);
                    break;
                case 4:
                    emit("    .word %d", data->value.num);
                    break;
                default:
                    fprintf(stderr, "Unsupported data size.\n");
                    exit(EXIT_FAILURE);
            }
        } else if (data->value.kind == symbol_) {
            String symbol = data->value.addr_symbol;
            emit("    .word %.*s", symbol.size, symbol.text);
        }
    }
}

void gen_store_r1_value_to_r0_addr(Type* ty) {
    // r0: destination address
    // r1: value to store

    switch (ty->size) {
        case 1:
            emit("    strb r1, [r0]");
            break;
        case 2:
            emit("    strh r1, [r0]");
            break;
        case 4:
            emit("    str r1, [r0]");
            break;
        default:
            fprintf(stderr, "Unsupported store size.\n");
            exit(EXIT_FAILURE);
    }
}

void gen_load(Type* ty) {
    // r0: source address
    // r0: loaded value

    switch (ty->size) {
        case 1:
            emit("    ldrsb r0, [r0]");
            break;
        case 2:
            emit("    ldrsh r0, [r0]");
            break;
        case 4:
            emit("    ldr r0, [r0]");
            break;
        default:
            fprintf(stderr, "Unsupported load size.\n");
            exit(EXIT_FAILURE);
    }
}

void gen_expr(Expr* expr) {
    switch(expr->kind) {
        case binary__: {
            printf("binary not implemented yet");
            exit(1);
        } break;
        case raw_integer__: {
            emit("    ldr r0, =%d", expr->num);
        } break;
        case ident__: {
            Entity* e = expr->ident->entity;
            if (e->is_const) {
                switch (e->value.kind) {
                    case num_: {
                        emit("    ldr r0, =%d", e->value.num);
                    } break;
                    case symbol_: {
                        String symbol = e->value.addr_symbol;
                        emit("    ldr r0, =%.*s",
                            symbol.size, symbol.text);
                    } break;
                }
            } else {
                gen_addr(expr);
                gen_load(expr->ty);
            }
        } break;
        default: {
            printf("Unknown expr.");
            exit(1);
        } break;
    }
}

void gen_addr(Expr* expr) {
    switch (expr->kind) {
        case ident__: {
            Entity* e = expr->ident->entity;
            if (e->is_local) {
                emit("    add r0, r7, #%d", e->offset);
            } else {
                String symbol = e->value.addr_symbol;
                emit("    ldr r0, =%.*s", symbol.size, symbol.text);
            }
        } break;
        default: {
            printf("Compiler bug: Unable to get address.\n");
            exit(1);
        } break;
    }
}

void gen_stmt(Stmt* stmt) {
    switch(stmt->kind) {
        case assign__: {
            Expr* lhs = stmt->assign->lhs;
            Expr* rhs = stmt->assign->rhs;
            gen_expr(rhs);
            emit("push {r0}");
            gen_addr(lhs);
            emit("pop {r1}");
            gen_store_r1_value_to_r0_addr(lhs->ty);
        } break;
        case if_stmt__: {
            If* if_stmt = stmt->if_stmt;
            int id = next_unique_label_index();
            gen_expr(if_stmt->cond);
            emit("    cmp r0, #0");
            if (if_stmt->otherwise) {
                emit("    beq .else_%d", id);
            } else {
                emit("    beq .end_%d", id);
            }
            gen_stmt(if_stmt->then);
            if (if_stmt->otherwise) {
                emit("    b .end_%d", id);
                emit(".else_%d:", id);
                gen_stmt(if_stmt->otherwise);
            }
            emit(".end_%d:", id);
        } break;
        case while_stmt__: {
            printf("while not implemented yet");
            exit(1);
        } break;
        case decl_stmt__: {
            Decl* decl = stmt->decl_stmt;
            if (decl->init_value && !decl->is_constant) {
                gen_expr(decl->init_value);
                emit("    mov r1, r0");
                emit("    add r0, r7, #%d", decl->entity->offset);
                gen_store_r1_value_to_r0_addr(decl->entity->ty);
            }
        } break;
        case block_stmt__: {
            for (int i = 0; i < stmt->block_stmt.count; i++) {
                 gen_stmt(stmt->block_stmt.items[i]);
            }
        } break;
    }
}

void emit_func(Func* func) {
    emit(".global %.*s", func->name.size, func->name.text);
    emit(".type %.*s, %%function", func->name.size, func->name.text);
    emit(".thumb_func");
    emit("%.*s:", func->name.size, func->name.text);
    int saved_regs_size = 9 * 4;
    int stack_size = align(func->stack_size + saved_regs_size, 8) - saved_regs_size;
    // Prologue.
    emit("    push.w {r4-r11, lr}");
    emit("    sub sp, sp, #%d", stack_size);
    emit("    mov r7, sp");

    // Handle parameters:
    if (func->params.count > 4) {
        printf("Currently only support at most 4 parameters.");
        exit(1);
    }
    // At the moment when a function is called, the arguments are
    // stored in r0 ~ r3 depending on the number of arguments allowed.
    // Here we just bring those register stuff to the stack.
    for (int i = 0; i < func->params.count; i++) {
        Entity* param = func->params.items[i];
        switch (param->ty->size) {
            case 1:
                emit("    strb r%d, [r7, #%d]", i, param->offset);
                break;
            case 2:
                emit("    strh r%d, [r7, #%d]", i, param->offset);
                break;
            case 4:
                emit("    str  r%d, [r7, #%d]", i, param->offset);
                break;
            default:
                fprintf(stderr, "Unsupported parameter size.\n");
                exit(EXIT_FAILURE);
        }
    }

    // Generate function body.
    for (int i = 0; i < func->body.count; i++) {
        gen_stmt(func->body.items[i]);
    }


    // Epilogue.
    emit(".return_%.*s:", func->name.size, func->name.text);
    emit("    mov sp, r7");
    emit("    add sp, sp, #%d", stack_size);
    emit("    pop.w {r4-r11, pc}");
    emit(".ltorg");
}

void codegen(void) {
    emit(".syntax unified");
    emit(".cpu cortex-m3");
    emit(".thumb");
    emit(".eabi_attribute 25, 1"); // Preserve 8-byte stack alignment across calls.

    emit(".section .data");
    emit(".balign 4");
    for (int i = 0; i < program.data_arr.count; i++) {
        emit_data(program.data_arr.items[i]);
    }

    emit(".section .text");
    emit(".balign 4");
    for (int i = 0; i < program.func_arr.count; i++) {
        emit_func(program.func_arr.items[i]);
    }
}
