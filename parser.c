bool stmt_parray_add(Stmt_PArray* arr, Stmt* item) {
    if (arr->count == arr->capacity) grow_array(arr, sizeof(item));
    arr->items[arr->count] = item;
    arr->count += 1;
    return true;
}

bool decl_parray_add(Decl_PArray* arr, Decl* item) {
    if (arr->count == arr->capacity) grow_array(arr, sizeof(item));
    arr->items[arr->count] = item;
    arr->count += 1;
    return true;
}

bool type_spec_parray_add(Type_Spec_PArray* arr, Type_Spec* item) {
    if (arr->count == arr->capacity) grow_array(arr, sizeof(item));
    arr->items[arr->count] = item;
    arr->count += 1;
    return true;
}

typedef struct {
    Token_Array tokens;
    int index;
    int error_count;
    Token eof_token;
} Parser;

Parser new_parser(Token_Array arr) {
    Parser p = {0};
    p.tokens = arr;

    Token eof_token = {0};
    eof_token.kind = EOF_TOKEN;

    if (arr.count > 0) {
        Token* last = &arr.items[arr.count - 1];
        eof_token.loc.start_row = eof_token.loc.end_row = last->loc.end_row;
        eof_token.loc.start_col = eof_token.loc.end_col = last->loc.end_col + 1;
    }
    p.eof_token = eof_token;
    return p;
}


_Noreturn void report_syntax_error(Location loc, const char* fmt, ...) {
    fprintf(stderr, "%d:%d: Syntax error: ", loc.start_row+1, loc.start_col+1);
    va_list args;
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
    fprintf(stderr, "\n");
    exit(EXIT_FAILURE);
}

Decl* parse_decl(Parser* p);

Token* cur_token(Parser* p) {
    if (p->index >= p->tokens.count) {
        return &p->eof_token;
    } else {
        return &p->tokens.items[p->index];
    }
}

Token* peek_token(Parser* p) {
    if (p->index+1 >= p->tokens.count) {
        return &p->eof_token;
    } else {
        return &p->tokens.items[p->index+1];
    }
}

void advance_token(Parser* p) {
    if (p->index < p->tokens.count) {
        p->index += 1;
    }
}

void assert_eat(Parser* p, TokenKind expect_kind) {
    Token* cur_tok = cur_token(p);
    TokenKind cur_kind = cur_token(p)->kind;
    if (cur_kind == expect_kind) {
        advance_token(p);
    } else {
        report_syntax_error(cur_tok->loc, "expect to eat %d kind token but got %d.\n", expect_kind, cur_kind);
    }
}

bool try_eat(Parser* p, TokenKind expect_kind) {
    TokenKind cur_kind = cur_token(p)->kind;
    if (cur_kind == expect_kind) {
        advance_token(p);
        return true;
    } else {
        return false;
    }
}

bool is_primitive_type_token(Token* t) {
    return (t->kind > PRIMITIVE_TYPE_BEGIN && t->kind < PRIMITIVE_TYPE_END);
}

Ident parse_ident(Parser* p) {
    Token* tok = cur_token(p);
    if (tok->kind != IDENT) {
        report_syntax_error(tok->loc, "Unable to parse ident here.\n");
    }
    Ident ident = {0};
    ident.loc = tok->loc;
    ident.name = tok->ident;
    advance_token(p);
    return ident;
}

Type_Spec* parse_type(Parser* p);

Decl* parse_param(Parser* p) {
    Decl* param = calloc(1, sizeof(Decl));
    if(!(cur_token(p)->kind == IDENT)) {
        report_syntax_error(cur_token(p)->loc, "Expected a parameter name here.\n");
    }
    param->ident = parse_ident(p);
    if (!try_eat(p, ':')) {
        report_syntax_error(cur_token(p)->loc, "After parameter name, expected to see ':' here.\n");
    }
    param->type_spec = parse_type(p);

    return param;
}

Decl_PArray parse_param_list(Parser* p) {
    Decl_PArray params = {0};
    assert_eat(p, '(');
    if (try_eat(p, ')')) {
        return params;
    }
    do {
        Decl* param = parse_param(p);
        decl_parray_add(&params, param);
    } while (try_eat(p, ','));

    if (!try_eat(p, ')')) {
        report_syntax_error(cur_token(p)->loc, "Expected ',' or ')' after parameter.\n");
    }

    return params;
}

Type_Spec* parse_type(Parser* p) {
    Type_Spec* type_spec = calloc(1, sizeof(Type_Spec));
    Token* token = cur_token(p);
    if (is_primitive_type_token(token)) {
        type_spec->kind = primitive__;
        type_spec->primitive = token->kind;
        advance_token(p);
    } else if (token->kind == IDENT) {
        type_spec->kind = named__;
        type_spec->name = token->ident;
        advance_token(p);
    // @Robustness: Find a more reliable way to recognize function types.
    } else if (try_eat(p, '(')) {
        type_spec->kind = func__;
        type_spec->func = calloc(1, sizeof(Func_Type_Spec));
        if (!try_eat(p, ')')) {
            do {
                Type_Spec* param_type = parse_type(p);
                type_spec_parray_add(&type_spec->func->param_types, param_type);
            } while (try_eat(p, ','));

            if (!try_eat(p, ')')) {
                report_syntax_error(cur_token(p)->loc, "Expected ',' or ')' after parameter.\n");
            }
        }
        if (!try_eat(p, RIGHT_ARROW)) {
            report_syntax_error(cur_token(p)->loc, "Expected '->' after parameter list.\n");
        }
        type_spec->func->return_type = parse_type(p);
    } else {
        report_syntax_error(token->loc, "Unable to parse type here.");
    }

    // Parse trailing pointer declarators.
    while (try_eat(p, '*')) {
        Type_Spec* pointer_type = calloc(1, sizeof(Type_Spec));
        pointer_type->kind = pointer__;
        pointer_type->pointee = type_spec;
        type_spec = pointer_type;
    }
    return type_spec;
}

Stmt_PArray parse_block_stmt(Parser* p);

Func_Literal* parse_func_literal(Parser* p) {
    Func_Literal* func = calloc(1, sizeof(*func));

    func->params = parse_param_list(p);
    if (!try_eat(p, RIGHT_ARROW)) {
        report_syntax_error(cur_token(p)->loc, "Expect to see '->' here.");
    }
    func->return_type = parse_type(p);
    func->body = parse_block_stmt(p);

    return func;
}

Expr* parse_expr(Parser* p) {
    Expr* expr = calloc(1, sizeof(Expr));
    expr->loc = cur_token(p)->loc;
    if (INTEGER == cur_token(p)->kind) {
        // @TODO: Semantic compression.
        expr->kind = raw_integer__;
        expr->num = cur_token(p)->num;
        advance_token(p);
    } else if (IDENT == cur_token(p)->kind) {
        // @TODO: Semantic compression.
        expr->kind = ident__;
        Ident_Expr* ident = calloc(1, sizeof(Ident_Expr));
        ident->name = cur_token(p)->ident;
        expr->ident = ident;
        advance_token(p);
    } else if (cur_token(p)->kind == '(') {
        expr->kind = func_literal__;
        expr->func = parse_func_literal(p);
    } else {
        report_syntax_error(cur_token(p)->loc, "Unable to parse expr here.");
    }
    return expr;
}


Stmt* parse_stmt(Parser* p) {
    Stmt* stmt = calloc(1, sizeof(Stmt));
    Token* start_token = cur_token(p);
    // Statements can start with a named token or an ASCII punctuation token.
    switch (start_token->kind) {
        case IDENT: {
            if (peek_token(p)->kind == ':') {
                stmt->kind = decl_stmt__;
                stmt->decl_stmt = parse_decl(p);
            } else {
                // @Wrong: The left-hand side of an assignment can be any
                // assignable expression, including one that starts with punctuation.
                stmt->kind = assign__;
                Assign* assign = calloc(1, sizeof(Assign));
                assign->lhs = parse_expr(p);

                if (try_eat(p, '=') == false) {
                    report_syntax_error(cur_token(p)->loc, "Expect to see '=' in assignment.\n");
                }
                assign->rhs = parse_expr(p);
                // @Incomplete: Assignments involving struct or function literals
                // may not require a trailing semicolon.
                if (try_eat(p, ';') == false) {
                    report_syntax_error(cur_token(p)->loc, "Expect to see ';' at the end of statement.\n");
                }
                stmt->assign = assign;
            }
        } break;
        case WHILE: { // @TODO
            stmt->kind = while_stmt__;
        } break;
        case IF: {
            stmt->kind = if_stmt__;
            If* if_stmt = calloc(1, sizeof(If));
            advance_token(p);
            if_stmt->cond = parse_expr(p);
            if_stmt->then = parse_stmt(p);
            if (try_eat(p, ELSE)) {
                if_stmt->otherwise = parse_stmt(p);
            }
            stmt->if_stmt = if_stmt;
        } break;
        case '{':/*}*/ {
            stmt->kind = block_stmt__;
            stmt->block_stmt = parse_block_stmt(p);
        } break;
        default: {
            report_syntax_error(cur_token(p)->loc, "Unable to parse statement here.\n");
        }
    }

    return stmt;
}

Stmt_PArray parse_block_stmt(Parser* p) {
    Stmt_PArray stmts = {0};
    assert_eat(p, '{'); // }{
    if (try_eat(p, '}')) {
        return stmts;
    }
    do {
        if (cur_token(p)->kind == EOF_TOKEN) { // {
            report_syntax_error(cur_token(p)->loc, "Expected '}' before end of file.");
        }
        int start = p->index;
        Stmt* stmt = parse_stmt(p);
        if (p->index <= start) {
            report_syntax_error(cur_token(p)->loc, "Compiler bug: parsed 0 length statement.");
        }
        stmt_parray_add(&stmts, stmt); // {
    } while (!try_eat(p, '}'));
    return stmts;
}

Decl* parse_decl(Parser* p) {
    Decl* decl = calloc(1, sizeof(Decl));

    if (cur_token(p)->kind != IDENT) {
        report_syntax_error(cur_token(p)->loc, "expect to see an identifier at the start of a declaration.\n");
    }
    decl->ident = parse_ident(p);

    if (try_eat(p, ':') == false) {
        report_syntax_error(cur_token(p)->loc, "We have parsed an identifier, then we expect to see a colon.");
    }
    decl->type_spec = parse_type(p);

    if (try_eat(p, ':')) {
        decl->is_constant = true;
    } else if (try_eat(p, '=')) {
        decl->is_constant = false;
    } else if (try_eat(p, ';')) {
        return decl;
    } else {
        report_syntax_error(cur_token(p)->loc, "In declaration, we expect ':', '=' or ';' after type.\n");
    }

    decl->init_value = parse_expr(p);
    bool end_with_semicolon = true;
    if (decl->init_value->kind == func_literal__) {
        end_with_semicolon = false;
    }
    if (end_with_semicolon) {
        if (try_eat(p, ';') == false) {
            report_syntax_error(cur_token(p)->loc, "We have reached the end of a normal declaration, so we expect to see a ';'.\n");
        }
    }
    return decl;
}


// Position: Type : struct {x: i32; b: i32};
// var_1: i32 = 5;
// const_1: i32: 12;
// func_1 : (i32, i16)-> i32 : (param_1: i32, param_2: i16) -> i32 {...}
Decl_PArray parse(Token_Array tokens) {
    Decl_PArray decls = {0};
    Parser p = new_parser(tokens);
    while (p.index < p.tokens.count) {
        Token* tok = cur_token(&p);
        if (tok->kind == EOF_TOKEN) {
            report_syntax_error(cur_token(&p)->loc, "Consumed all given tokens at parsing phase.\n");
        }
        if (tok->kind != IDENT) {
            fprintf(stderr, "Expected an identifier at the start of a declaration.\n");
        }

        int start = p.index;
        Decl* decl = parse_decl(&p);
        if (!decl || p.index <= start) break;
        decl_parray_add(&decls, decl);
    }
    return decls;
}
