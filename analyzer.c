Program program = {0};
Scope global_scope = {0};
int unique_func_index = 0;

Type i8_type  = {.kind=ty_i8_,  .size = 1, .align = 1};
Type i16_type = {.kind=ty_i16_, .size = 2, .align = 2};
Type i32_type = {.kind=ty_i32_, .size = 4, .align = 4};

bool is_small_size_type(Type* ty) {
    return ty->size <= 4;
}

int align(int num, int align) {
    int extra = num % align;
    if (extra == 0) return num;
    return num + align - extra;
}

bool func_parray_add(Func_PArray* arr, Func* item) {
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
    char* buff = calloc(1, 50); // @Temporary: The buffer size is arbitrary.
    snprintf(buff, 50, "unique.func_%d", unique_func_index);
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

void enter_new_scope(Func_Analyzer* fa) {
    Scope* new_scope = calloc(1, sizeof(Scope));
    new_scope->outer = fa->scope;
    fa->scope = new_scope;
}

void exit_cur_scope(Func_Analyzer* fa) {
    Scope* old = fa->scope;
    fa->scope = fa->scope->outer;

    free(old->entities.items);
    free(old);
}

void scope_add_entity(Scope* scope, Entity* e) {
    entity_parray_add(&scope->entities, e);
}

bool string_is_equal(String a, String b) {
    if (a.size != b.size) return false;
    for (int i = 0; i < a.size; i++) {
        if (a.text[i] != b.text[i]) return false;
    }
    return true;
}

Entity* resolve_symbol_in_one_scope(Scope* scope, String symbol) {
    if (scope == NULL) return NULL;
    // @Speed: Consider a hash map for faster symbol lookup.
    for (int i = 0; i < scope->entities.count; i++) {
        Entity* e = (Entity*)scope->entities.items[i];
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
            return resolve_symbol(scope->outer, symbol);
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
    return e;
}

Entity* new_global_const_entity(String name, Type* ty, Comptime_Value val) {
    Entity* e = calloc(1, sizeof(Entity));
    e->name = name;
    e->ty = ty;
    e->is_local = false;
    e->is_const = true;
    e->value = val;
    return e;
}

Entity* new_global_var_entity(String name, Type* ty, String addr_symbol) {
    Entity* e = calloc(1, sizeof(Entity));
    e->name = name;
    e->ty = ty;
    e->is_local = false;
    e->is_const = false;
    e->value.kind = symbol_;
    e->value.addr_symbol = addr_symbol;
    return e;
}

Entity* new_local_const_entity(String name, Type* ty, Comptime_Value val) {
    Entity* e = calloc(1, sizeof(Entity));
    e->name = name;
    e->ty = ty;
    e->is_local = true;
    e->is_const = true;
    e->value = val;
    return e;
}

Entity* new_local_var_entity(String name, Type* ty, int offset) {
    Entity* e = calloc(1, sizeof(Entity));
    e->name = name;
    e->ty = ty;
    e->is_local = true;
    e->is_const = false;
    e->offset = offset;
    return e;
}

Type* analyze_type(Scope* sc, Type_Spec* type_spec);

static Type* analyze_return_type(Scope* sc, Type_Spec* spec) {
    static Type void_type = {.kind=ty_void_, .align=1};
    if (spec->kind == named__ && string_is_equal(spec->name, (String){"void", 4})) {
        return &void_type;
    }
    return analyze_type(sc, spec);
}

Type* analyze_type(Scope* sc, Type_Spec* type_spec) {
    switch (type_spec->kind) {
        case primitive__: {
            switch(type_spec->primitive) {
                case I8: {
                    return &i8_type;
                } break;
                case I16: {
                    return &i16_type;
                } break;
                case I32: {
                    return &i32_type;
                } break;
                default: {
                    report_semantic_error(type_spec->loc, "Compiler bug: Unknown primitive type at analyze phase.");
                } break;
            }
        } break;
        case func__: {
            Type* ty = calloc(1, sizeof(Type));
            for (int i = 0; i < type_spec->func->param_types.count; i++) {
                Type* cur_ty = analyze_type(sc, type_spec->func->param_types.items[i]);
                type_parray_add(&ty->param_types, cur_ty);
            }
            ty->return_type = analyze_return_type(sc, type_spec->func->return_type);
            ty->size = 4;
            ty->align = 4;
            ty->kind = ty_func_;
            return ty;
        } break;
        default: {
            report_semantic_error(type_spec->loc, "Unknown type at analyze phase.");
            break;
        }
    }
}

void analyze_expr(Func_Analyzer* fa, Expr* expr) {
    switch(expr->kind) {
        case binary__: {
            report_semantic_error(expr->loc, "Binary not implemented yet.");
        } break;
        case raw_integer__: {
            expr->ty = &i32_type;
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
            // @Note: Local functions cannot capture variables from enclosing functions.
            Type* ty = analyze_func_literal(expr->func);
            expr->ty = ty;
        } break;
    }
}

void analyze_stmt(Func_Analyzer* fa, Stmt* stmt) {
    switch(stmt->kind) {
        case assign__: {
            analyze_expr(fa, stmt->assign->lhs);
            analyze_expr(fa, stmt->assign->rhs);
            // @TODO: Check that the left and right sides have compatible types.
            // @TODO: Check that the left-hand side is assignable.
        } break;
        case if_stmt__: {
            analyze_expr(fa, stmt->if_stmt->cond);
            analyze_stmt(fa, stmt->if_stmt->then);
            if (stmt->if_stmt->otherwise != NULL) {
                analyze_stmt(fa, stmt->if_stmt->otherwise);
            }
        } break;
        case while_stmt__: {
            analyze_expr(fa, stmt->while_stmt->cond);
            analyze_stmt(fa, stmt->while_stmt->body);
        } break;
        case decl_stmt__: {
            Decl* the_decl = stmt->decl_stmt;
            Type* ty = analyze_type(fa->scope, the_decl->type_spec);
            String name = the_decl->ident.name;
            if(resolve_symbol_in_one_scope(fa->scope, name) != NULL) {
                report_semantic_error(the_decl->ident.loc, "This identifier already defined.");
            }

            Entity* e;
            if (the_decl->is_constant) {
                Comptime_Value val = analyze_const_expr(fa->scope, the_decl->init_value);
                e = new_local_const_entity(name, ty, val);
            } else {
                int aligned_offset = align(fa->cur_offset, ty->align);
                e = new_local_var_entity(name, ty, aligned_offset);
                fa->cur_offset = aligned_offset + ty->size;
                if (the_decl->init_value) {
                    analyze_expr(fa, the_decl->init_value);
                }
                entity_parray_add(&fa->local_vars, e);
            }
            entity_parray_add(&fa->scope->entities, e);
            the_decl->entity = e;
        } break;
        case block_stmt__: {
            analyze_block(fa, stmt->block_stmt);
        } break;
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
        Decl* param_decl = params.items[i];
        if (resolve_symbol_in_one_scope(fa->scope, param_decl->ident.name)) {
            report_semantic_error(param_decl->ident.loc, "This symbol already defined.");
        }

        Type* param_ty = analyze_type(fa->scope, param_decl->type_spec);
        int aligned_offset = align(fa->cur_offset, param_ty->align);
        Entity* e = new_local_var_entity(param_decl->ident.name, param_ty, aligned_offset);
        fa->cur_offset = aligned_offset + param_ty->size;
        entity_parray_add(&fa->local_vars, e);
        scope_add_entity(fa->scope, e);
        entity_parray_add(&analyzed_params, e);
        param_decl->entity = e;
    }
    return analyzed_params;
}

Type* analyze_func_literal(Func_Literal* func_lit) {
    Type* return_type = analyze_return_type(&global_scope, func_lit->return_type);
    Func_Analyzer fa = {.scope = &global_scope};
    enter_new_scope(&fa);
    Entity_PArray params = analyze_params(&fa, func_lit->params);
    fa.cur_return_type = return_type;
    analyze_block(&fa, func_lit->body);
    exit_cur_scope(&fa);

    Type* ty = calloc(1, sizeof(Type));
    ty->kind = ty_func_;
    ty->return_type = return_type;
    ty->size = 4;
    ty->align = 4;

    for (int i = 0; i < params.count; i++) {
        type_parray_add(&ty->param_types, params.items[i]->ty);
    }

    Func* func = calloc(1, sizeof(Func));
    func->name = func_lit->unique_name.size ? func_lit->unique_name : next_unique_func_name();
    func->params = params;
    func->body = func_lit->body;
    func->stack_size = fa.cur_offset; // @Smell: Consider computing the stack size after semantic analysis.
    func_lit->unique_name = func->name;
    func_parray_add(&program.func_arr, func);

    return ty;
}

Comptime_Value analyze_const_expr(Scope* sc, Expr* expr) {
    Comptime_Value val = {0};
    switch (expr->kind) {
        case raw_integer__: {
            expr->ty = &i32_type; // Integer literals default to i32.
            val.kind = num_;
            val.num = expr->num;
        } break;
        case ident__: {
            Entity* e = resolve_symbol(sc, expr->ident->name);
            if (e == NULL) {
                report_semantic_error(expr->loc, "Unknown identifier.");
            }
            if (!e->is_const) {
                report_semantic_error(expr->loc, "This identifier is not a constant.");
            }
            val = e->value;
            expr->ident->entity = e;
            expr->ty = e->ty;
        } break;
        case func_literal__: {
            expr->ty = analyze_func_literal(expr->func);
            val.kind = symbol_;
            val.addr_symbol = expr->func->unique_name;
        }break;
        default: {
            report_semantic_error(expr->loc, "Constant expression of this kind is not implemented yet.");
        } break;
    }
    return val;
}

void analyze_global_decl(Decl* decl) {
    if(resolve_symbol(&global_scope, decl->ident.name)) {
        report_semantic_error(decl->ident.loc, "This identifier already defined.");
    }

    Type* ty = analyze_type(&global_scope, decl->type_spec);

    Entity* e;
    if (decl->is_constant) {
        if (!decl->init_value) {
            report_semantic_error(decl->type_spec->loc, "Constant must have an initializer.");
        }
        // A top-level function constant exposes its declared name to the linker.
        if (decl->init_value->kind == func_literal__) {
            decl->init_value->func->unique_name = decl->ident.name;
        }
        Comptime_Value val = analyze_const_expr(&global_scope, decl->init_value);
        e = new_global_const_entity(decl->ident.name, ty, val);
    } else {
        if (!decl->init_value) {
            Data* data = calloc(1, sizeof(Data));
            data->name = decl->ident.name;
            data->ty = ty;
            data->is_initialized = false;
            data_parray_add(&program.data_arr, data);
            e = new_global_var_entity(decl->ident.name, ty, data->name);
        } else {
            Comptime_Value val = analyze_const_expr(&global_scope, decl->init_value);
            if (is_small_size_type(ty)) {
                Data* data = calloc(1, sizeof(Data));
                data->name = decl->ident.name;
                data->ty = ty;
                data->is_initialized = true;
                data->value = val;
                data_parray_add(&program.data_arr, data);
                e = new_global_var_entity(decl->ident.name, ty, data->name);
            } else {
               // The value must be a symbol here.
               e = new_global_var_entity(decl->ident.name, ty, val.addr_symbol);
            }
        }
    }

    decl->entity = e;
    // Add the entity to the global scope.
    scope_add_entity(&global_scope, e);
}

void analyze_program(Decl_PArray decls) {
    for (int i = 0; i < decls.count; i++) {
        Decl* cur_decl = decls.items[i];
        analyze_global_decl(cur_decl);
    }
}
