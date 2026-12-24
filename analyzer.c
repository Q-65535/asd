#include<stdio.h>
#include<stdlib.h>
#include<stdbool.h>
#include <stdarg.h>
#include <string.h>
#include "asd.h"

Program program = {0};
Scope global_scope = {0};
int unique_func_index = 0;

Type i8_type  = {.kind=ty_i8_,  .size = 1, .align = 1};
Type i16_type = {.kind=ty_i16_, .size = 2, .align = 2};
Type i32_type = {.kind=ty_i32_, .size = 4, .align = 4};

bool func_parray_add(Func_PArray* arr, Func item) {
    if (arr->count == arr->capacity) grow_array(arr, sizeof(item));
    arr->items[arr->count] = item;
    arr->count += 1;
    return true;
}

bool type_parray_add(Type_PArray* arr, Type* item) {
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

bool data_parray_add(Data_PArray* arr, Data* item) {
    if (arr->count == arr->capacity) grow_array(arr, sizeof(item));
    arr->items[arr->count] = item;
    arr->count += 1;
    return true;
}

String next_unique_func_name() {
    String result;
    char* buff = calloc(1, 30); // @Temporary: I just picked a random size...
    snprintf(buff, 80, "func_%d", unique_func_index);
    int size = strlen(buff);
    result.text = buff;
    result.size = size;
    unique_func_index += 1;
    return result;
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

Type* analyze_type(Scope* sc, Type_Spec* type_spec) {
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

void analyze_expr(Func_Analyzer* fa, Expr* expr) {
    switch(stmt->kind) {
        case binary__: {
            // @Incomplete: Binary not implemented yet.
        } break;
        case raw_integer__: {
            expr.ty = &i32_type;
        } break;
        case ident__: {
            Entity* e = resolve_symbol(fa->scope, expr->ident->name);
            if (e == NULL) {
                report_semantic_error(expr->loc, "Unknown identifier.");
            }
            expr->ident->entity = e;
            expr->ty = e->ty;
        } break;
        case func_literal__: {
            Type* ty = analyze_func_literal(fa->sc, expr->func);
            expr->ty = ty;
        } break;
    }
}

void analyze_stmt(Func_Analyzer* fa, Stmt* stmt) {
    switch(stmt->kind) {
        case assign__: {
            analyze_expr(fa, stmt->assign->lhs);
            analyze_expr(fa, stmt->assign->rhs);
            // @TODO: type match check.
            break;
        }
        case if_stmt__: {
            analyze_expr(fa, stmt->if_stmt->cond);
            analyze_stmt(fa, stmt->if_stmt->then);
            analyze_stmt(fa, stmt->if_stmt->otherwise);
        }
        case while_stmt__: {
            analyze_expr(fa, stmt->while_stmt->cond);
            analyze_stmt(fa, stmt->while_stmt->body);
            break;
        }
        case decl_stmt__: {
            Decl* the_decl = stmt->decl_stmt;
            Type* ty = analyze_type(fa->scope, the_decl->type_spec);
            String name = the_decl->ident.name;
            if(resolve_symbol_in_one_scope(fa->sc, name) != NULL) {
                report_semantic_error(the_decl->ident.loc, "This identifier already defined.");
            }

            Entity* e = new_entity(name, ty);
            e->is_local = true;
            // Local const symbol doesn't occupy stack space.
            if (the_decl->is_constant) {
                e->is_const = true;
                Comptime_Value val = analyze_const_expr(fa->sc, the_decl->init_value);
                e->value = val;
            } else {
                e->is_const = false;
                analyze_expr(fa, the_decl->init_value);
                // Local var symbol do occupy stack space.
                e->offset = fa->cur_offset;
                fa->cur_offset += size_of_type(ty);
                entity_parry_add(&fa->local_vars, e);
            }
            entity_parry_add(&fa->scope->entities, e);
        } break;
        case block_stmt__: {
            analyze_block(fa, stmt->block_stmt);
            break;
        }
    }
}

void analyze_block(Func_Analyzer* fa, Stmt_PArray block) {
    enter_new_scope(fa);
    for (int i = 0; i < block.count; i++) {
         analyze_stmt(fa, block.items[i]);
    }
    exit_cur_scope(fa);
}

Entity_PArray analyze_params(Func_Analyzer* fa, Decl_PArray params) {
    Entity_PArray analyzed_params = {0};
    for (int i = 0; i < params.count; i++) {
        Decl* param_decl = &params.item[i]->decl;
        String param_name = param_decl->ident.ident;
        Type* param_ty = analyze_type(fa->scope, param_decl->type_info);
        Entity* e = new_entity(param_name, param_ty);
        entity_array_add(&fa->local_vars, e);
        scope_add_entity(&fa->scope, e);
        entity_array_add(analyzed_params, e);
    }
}

Type* analyze_func_literal(Scope* sc, Func_Literal* func_lit) {
    Func_Analyzer fa = {.sc = sc};
    enter_new_scope(&fa);
    Entity_PArray params = analyze_params(&fa, func_lit->params);
    Type* return_type = analyze_type(fa.sc, func_lit->return_type);
    fa.cur_return_type = return_type;
    analyze_block(&fa, func_lit->body);

    Type* ty = calloc(1, sizeof(Func));
    ty->kind = ty_func_;
    for (int i = 0; i < params.count; i++) {
        type_parray_add(&ty->param_types, params.items[i]->ty);
        ty->return_type = return_type;
    }

    Func* func = calloc(1, sizeof(Func));
    func->name = next_unique_func_name();
    func->params = params;
    func->body = func->body;
    func->stack_size = cur_offset; // @Smell: Maybe calculate stack size after analyze.
    func_lit->unique_name = func->name;
    func_parray_add(&program.func_arr, func);

    return ty;
}

Comptime_Value analyze_const_expr(Scope* sc, Expr* expr) {
    Comptime_Value val = {0};
    if (expr->kind == raw_integer__) {
        expr->ty = &i32_type; // Defalut raw integer type is i32
        val.kind = num_;
        val.num = expr->num;
    } else if (expr->kind == ident__) {
        Entity* e = resolve_symbol(sc, expr->ident);
        if (e == NULL) {
            report_semantic_error(expr->loc, "Unknown identifier.");
        }
        if (!e->is_const) {
            report_semantic_error(expr->loc, "This identifier is not a constant.");
        }
        val = e->value;
        expr->ty = e->ty;
    } else if (expr-kind == func_literal__) {
        Type* ty = analyze_func_literal(sc, expr->func);
        expr->ty = ty;
    }
    return val;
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
        Data* data = calloc(1, sizeof(Data));
        data->name = decl->ident.name;
        data->ty = ty;
        data->value = val;
        data_parray_add(&program.data_arr, data);

        e->value.kind = symbol_;
        e->value.addr_symbol = data->name;
    } else {
        e->value = val;
    }

    // add to scope.
    scope_add_entity(&global_scope, e);
}

analyze_program(Decl_PArray decls) {
    Func_PArray funcs = {0};
    Scope sc = {0};
    for (int i = 0; i < decls.count; i++) {
        Decl* cur_decl = decls[i];
        analyze_global_decl(cur_decl);
    }
}
