#include<stdio.h>
#include<stdlib.h>
#include<stdbool.h>
#include <stdarg.h>
#include "asd.h"

Type i8_type  = {.kind=ty_i8_,  .size = 1, .align = 1};
Type i16_type = {.kind=ty_i16_, .size = 2, .align = 2};
Type i32_type = {.kind=ty_i32_, .size = 4, .align = 4};

bool func_array_add(Func_Array* arr, Func item) {
    if (arr->count == arr->capacity) grow_array(arr, sizeof(item));
    arr->items[arr->count] = item;
    arr->count += 1;
    return true;
}

bool entity_array_add(Entity_Array* arr, Entity* item) {
    if (arr->count == arr->capacity) grow_array(arr, sizeof(item));
    arr->items[arr->count] = item;
    arr->count += 1;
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
    Scope* outer;
    Entity_Array entities;
} Scope;

typedef struct {
    Type* cur_return_type;
    int cur_offset;
    Scope* scope;
    Entity_Array local_vars;
} Func_Analyzer;

void enter_new_scope(Func_Analyzer* fa) {
    Scope* new_scope = calloc(1, sizeof(Scope));
    new_scope->outer = s;
    fa->scope = new_scope;
}

void exit_cur_scope(Func_Analyzer* fa) {
    fa->scope = fa->scope->outer;
}

void scope_add_entity(Scope* scope, Entity* e) {
    entity_array_add(&scope->entities, e);
}

Entity* resolve_symbol_in_one_scope(Scope* scope, String symbol) {
    if (scope == NULL) return NULL;
    // @Speed: We can use hashmap for faster lookup.
    for (int i = 0; i < scope->entities.count; i++) {
        Entity* e = (Entity*)scope->entities.pointers[i];
        if (string_is_equal(e->name, symbol)) {
            return e;
        }
    }
    return NULL;
}

Entity* resolve_symbol(Scope* scope, String symbol) {
    Entity* e = resolve_symbol_in_one_scope(scope, symbol);
    if (e == NULL) {
        if (scope->outer) {
            resolve_symbol(scope->outer, symbol);
        } else {
            return NULL;
        }
    } else {
        return e;
    }
}

Entity* new_entity(String name, Type* ty) {
    Entity* e = calloc(1, sizeof(Entity));
    e->name = name;
    e->ty = ty;
}

Entity* new_local_var(Func_Analayzer* fa, String name, Type* ty) {
    Entity* e = new_entity(name, ty);
    entity_array_add(&fa->local_vars, e);
    scope_add_entity(&fa->scope, e);
    return e;
}

Entity* new_local_const(Func_Analayzer* fa, String name, Type* ty) {
    Entity* e = new_entity(name, ty);
    scope_add_entity(&fa->scope, e);
    return e;
}

Type* analyze_type(fa, *Ast type_ast) {
    switch (type_ast->kind == primitive_) {
        case primitive_: {
            switch(type_ast->content.primitive_type) {
                case I8: {
                    return &i8_type;
                    break;
                }
                case I16: {
                    return &i16_type;
                    break;
                }
                case I32: {
                    return &i32_type;
                    break;
                }
                default: {
                    printf("Unknown type at analyze phase.\n");
                    exit(1);
                    break;
                }
            }
            break;
        }
        default: {
            printf("Currently only support primitive type.\n");
            exit(1);
            break;
        }
    }
}

Entity_Array analyze_params(Func_Analyzer* fa, Ast_Array params) {
    Entity_Array analyzed_params = {0};
    for (int i = 0; i < params.count; i++) {
        Decl* param_decl = &params.item[i]->content.decl;
        String param_name = param_decl->ident.ident;
        Type* param_ty = analyze_type(fa, param_decl->type_info);
        Entity* e = new_entity(param_name, param_ty);
        entity_array_add(&fa->local_vars, e);
        scope_add_entity(&fa->scope, e);
        entity_array_add(analyzed_params, e);
    }
}

Func analyze_func(Scope* sc, Decl* func_decl) {
    Func_Analyzer fa = {.scope = sc};
    Func_Type func_type = decl.type_info->content.func_type;
    Entity_Array params = analyze_params(&fa, func_type.params);
    a.cur_return_type = analyze_type(&a, func_type.return_type);
    analyze_block(&a, cur_decl.value);
    Ast* body = cur_decl.value;
}

Func_Array analyze_program(Ast_Array asts) {
    Func_Array func_array = {0};
    Scope sc = {0};
    for (int i = 0; i < asts.count; i++) {
        Ast* cur_decl = asts[i];
        Decl* decl = &cur_decl->content.decl;
        if (decl->type_info->kind == func_) {
            Func f = analyze_func(&sc, decl);
            func_array_add(&func_array, f);
        } else {
            printf("not supported yet!\n");
        }
    }
}
