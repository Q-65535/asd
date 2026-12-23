#include<stdio.h>
#include<stdlib.h>
#include<stdbool.h>
#include <stdarg.h>
#include "asd.h"

Program program = {0};
Scope global_scope = {0};

Type i8_type  = {.kind=ty_i8_,  .size = 1, .align = 1};
Type i16_type = {.kind=ty_i16_, .size = 2, .align = 2};
Type i32_type = {.kind=ty_i32_, .size = 4, .align = 4};

bool func_parray_add(Func_PArray* arr, Func item) {
    if (arr->count == arr->capacity) grow_array(arr, sizeof(item));
    arr->items[arr->count] = item;
    arr->count += 1;
    return true;
}

bool entity_parray_add(Entity_PArray* arr, Entity* item) {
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
    Entity_PArray entities;
} Scope;

typedef struct {
    Type* cur_return_type;
    int cur_offset;
    Scope* scope;
    Entity_PArray local_vars;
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

Type* analyze_type(Func_Analyzer* fa, *Type_Spec type_spec) {
    switch (type_spec->kind == primitive__) {
        case primitive_: {
            switch(type_spec->primitive) {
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

Entity_PArray analyze_params(Func_Analyzer* fa, Ast_Array params) {
    Entity_PArray analyzed_params = {0};
    for (int i = 0; i < params.count; i++) {
        Decl* param_decl = &params.item[i]->decl;
        String param_name = param_decl->ident.ident;
        Type* param_ty = analyze_type(fa, param_decl->type_info);
        Entity* e = new_entity(param_name, param_ty);
        entity_array_add(&fa->local_vars, e);
        scope_add_entity(&fa->scope, e);
        entity_array_add(analyzed_params, e);
    }
}

Func* analyze_func(Scope* sc, Decl* func_decl) {
    
    Func_Analyzer fa = calloc(1, sizeof(Scope));
    fa->sc = sc;
    Func_Type func_type = decl.type_info->func_type;
    Entity_PArray params = analyze_params(&fa, func_type.params);
    a.cur_return_type = analyze_type(&a, func_type.return_type);
    analyze_block(&a, cur_decl.value);
    Ast* body = cur_decl.value;
}

Const analyze_const_expr(Scope* sc, Expr* expr) {

}

Func* analyze_global_decl(Decl* decl) {
    Entity* e = calloc(1, sizeof(Entity));
    e->is_local = false;
    e->is_const = decl->is_constant;

    Type* ty = analyze_type(&global_scope, decl->type_spec);
    e->ty = ty;

    Comptime_Value val = analyze_const_expr(&global_scope, decl->init_value);

    // Non-small data always allocated in analyze_const_expr()
    // Here we just need the address symbol
    if (!is_small_size_type(ty)) {
        e->value = val;
    }

    if (!decl->is_constant) {
        Data data = calloc(1, sizeof(Data));
        data->name = decl->ident.name;
        data->ty = ty;
        data->value = val;
        data_parray_add(&program.data_arr, data);
        e->value.kind = symbol_;
        e->value.addr_symbol = data->name;
    } {
        e->value = val;
    }

    // add to scope.
}

analyze_program(Decl_PArray decls) {
    Func_PArray funcs = {0};
    Scope sc = {0};
    for (int i = 0; i < decls.count; i++) {
        Decl* cur_decl = decls[i];
        analyze_global_decl(cur_decl);
    }
}
