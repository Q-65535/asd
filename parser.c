#include<stdio.h>
#include<stdlib.h>
#include<stdbool.h>
#include "asd.h"

typedef enum {
    program_ = 1,
    decl_,

    type_begin_,
    primitive_,
    func_,
    struct_,
    union_,
    type_end_,

    stmt_begin_,
    assign_,
    while_,
    if_,
    block_,
    stmt_end_,

    expr_begin_,
    binary_,
    raw_integer_,
    ident_,
    expr_end_,
} Ast_Kind;

typedef struct Ast Ast;

typedef struct {
    Ast** asts;
    int count;
    int capacity;
} Ast_Array;

typedef struct {
    Ast_Array decls;
} Program;


typedef struct {
    // Use array view?
    Ast_Array params;
    Ast* return_type;
} Func_Type;

typedef struct {
    Ast* lhs;
    Ast* rhs;
} Assign;

typedef struct {
    Ast* cond;
    Ast* then;
    Ast* otherwise;
} If;

typedef struct {
    Ast* cond;
    Ast* body;
} While;

typedef struct {
    TokenKind op;
    Ast* lhs;
    Ast* rhs;
} Binary;


typedef struct {
    Token ident;
    // @Future: In the future we may add more complex type like struct
    // which cannot be identified by just a token kind; in that case
    // we can use a union to represent either a primitive type by
    // TokenKind or a struct type name by String.
    // But for now, we just consider the simplest situation.
    Ast* type_info;
    bool is_constant;
    Ast* value;
} Decl;

struct Ast {
    // Location loc;
    Ast_Kind kind;

    union {
        Decl decl;
        Func_Type func_type;
        TokenKind primitive_type;

        Assign assign;
        If if_stmt;
        While while_stmt;
        // @Smell: Maybe we can use an array view here to represent block stmt?
        // Since once a block is constructed, it won't change in the future?
        // Note: An array view is just a fixed size array; you can "view" it
        // but can't change it (or at least it is desiged to be so).
        Ast_Array block_stmt;
        Ast_Array top_level_decls;

        Binary binary;
        int integer;
        String ident;
    } content;
};

bool ast_array_add(Ast_Array* arr, Ast* a) {
    if (arr->count == arr->capacity) {
        int enlarged_capacity = (arr->capacity+1)*2;
        void* data = realloc(arr->asts, enlarged_capacity * sizeof *arr->asts);
        if (data == NULL) {
            printf("Unable to realloc when trying to enlarge the AST array.\n");
            return false;
        }
        arr->asts = data;
        arr->asts[arr->count] = a;
        arr->count += 1;
        arr->capacity = enlarged_capacity;
    } else {
        arr->asts[arr->count] = a;
        arr->count += 1;
    }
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
        Token* last = &arr.tokens[arr.count - 1];
        eof_token.start_row = eof_token.end_row = last->end_row;
        eof_token.start_col = eof_token.end_col = last->end_col + 1;
    }
    p.eof_token = eof_token;
    return p;
}


Ast* parse_decl(Parser* p);

Token* cur_token(Parser* p) {
    if (p->index >= p->tokens.count) {
        return &p->eof_token;
    } else {
        // @Naming: Duplicate.
        return &p->tokens.tokens[p->index];
    }
}

void advance_token(Parser* p) {
    if (p->index < p->tokens.count) {
        p->index += 1;
    }
}

void assert_eat(Parser* p, TokenKind expect_kind) {
    TokenKind cur_kind = cur_token(p)->kind;
    if (cur_kind == expect_kind) {
        advance_token(p);
    } else {
        printf("expect to eat %d kind token but got %d.\n", expect_kind, cur_kind);
        exit(1);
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

Ast* parse_type(Parser* p);

// Only type nodes and their parameter declarations are owned here.
static void free_type(Ast* type) {
    if (!type) return;
    if (type->kind == func_) {
        Ast_Array params = type->content.func_type.params;
        for (int i = 0; i < params.count; ++i) {
            free_type(params.asts[i]->content.decl.type_info);
            free(params.asts[i]);
        }
        free(params.asts);
        free_type(type->content.func_type.return_type);
    }
    free(type);
}

// Parse name: type. The caller consumes ',' or ')'.
Ast* parse_param(Parser* p) {
    Token name = *cur_token(p);
    if (!try_eat(p, IDENT)) {
        fprintf(stderr, "Expected a parameter name.\n");
        p->error_count++;
        return NULL;
    }
    if (!try_eat(p, ':')) {
        fprintf(stderr, "Expected ':' after parameter name.\n");
        p->error_count++;
        return NULL;
    }

    Ast* type = parse_type(p);

    Ast* param = calloc(1, sizeof *param);
    param->kind = decl_;
    param->content.decl.ident = name;
    param->content.decl.type_info = type;
    return param;
}

Ast* parse_type(Parser* p) {
    Ast* ast = calloc(1, sizeof *ast);
    if (!ast) {
        p->error_count++;
        return NULL;
    }
    Token* token = cur_token(p);
    if (is_primitive_type_token(token)) {
        ast->kind = primitive_;
        ast->content.primitive_type = token->kind;
        advance_token(p);
        return ast;
    }
    if (!try_eat(p, '(')) {
        fprintf(stderr, "Expected a primitive or function type.\n");
        p->error_count++;
        free(ast);
        return NULL;
    }

    ast->kind = func_;
    Func_Type* func = &ast->content.func_type;
    if (!try_eat(p, ')')) {
        do {
            Ast* param = parse_param(p);
            if (!param) goto fail;
            if (!ast_array_add(&func->params, param)) {
                free_type(param->content.decl.type_info);
                free(param);
                p->error_count++;
                goto fail;
            }
        } while (try_eat(p, ','));

        if (!try_eat(p, ')')) {
            fprintf(stderr, "Expected ',' or ')' after parameter.\n");
            p->error_count++;
            goto fail;
        }
    }
    if (!try_eat(p, RIGHT_ARROW)) {
        fprintf(stderr, "Expected '->' after parameter list.\n");
        p->error_count++;
        goto fail;
    }
    func->return_type = parse_type(p);
    if (!func->return_type) goto fail;
    return ast;

fail:
    free_type(ast);
    return NULL;
}

Ast* parse_expr(Parser* p) {
    return NULL;
}

Ast* parse_stmt(Parser* p) {
    Ast* stmt = calloc(1, sizeof(Ast));
    Token* start_token = cur_token(p);
    switch (start_token->kind) {
        // @Wrong: Assignment statement does not always start with an
        // identifier, it can be an expression.
        case IDENT: {
            stmt->kind = assign_;
            Ast* lhs = calloc(1, sizeof(Ast));
            lhs->kind = ident_;
            lhs->content.ident = start_token->ident;
            advance_token(p);

            if (try_eat(p, '=') == false) {
                printf("Expect to see '=' in assignment.\n");
                return NULL;
            }
            Ast* rhs = parse_expr(p);
            if (try_eat(p, ';') == false) {
                printf("Expect to see ';' at the end of statement.\n");
                return NULL;
            }
            stmt->content.assign.lhs = lhs;
            stmt->content.assign.rhs = rhs;
            return stmt;
            break;
        }
        case WHILE: {
            stmt->kind = while_;
            break;
        }
        case IF: {
            stmt->kind = if_;
            break;
        }
        case '{': {
            stmt->kind = block_;
            break;
        }
        default: {
            printf("Unable to parse statement here.\n");
            return NULL;
        }
    }
}

Ast* parse_block_stmt(Parser* p) {
    assert_eat(p, '{'); // }
    Ast* block_stmt = calloc(1, sizeof(Ast));
    block_stmt->kind = block_; // {
    if (try_eat(p, '}')) {
        return block_stmt;
    }
    while (1) {
        if (cur_token(p)->kind == EOF_TOKEN) {
            printf("Expected '}' before EOF.\n");
            return NULL;
        }

        int start = p->index;
        Ast* stmt = parse_stmt(p);
        if (!stmt || p->index <= start) {
            return NULL;
        }
        ast_array_add(&block_stmt->content.block_stmt, stmt);
 /*{*/  if (cur_token(p)->kind == '}') {
            advance_token(p);
            break;
        }
    }
    return block_stmt;
}

// Position: struct: {x: i32; b: i32}
// var_1: i32 = 5;
// const_1: i32: 12;
// func_1 : (param_1: i32, param_2: i16) -> i32 : {...}
Ast* parse_decl(Parser* p) {
    Ast* decl_ast = calloc(1, sizeof(Ast));
    decl_ast->kind = decl_;
    Decl* decl = &decl_ast->content.decl;

    if (cur_token(p)->kind != IDENT) {
        printf("expect to see an identifier at the start of a declaration.\n");
        p->error_count += 1;
        return NULL;
    }
    decl->ident = *cur_token(p);
    advance_token(p);

    if (try_eat(p, ':') == false) {
        printf("We have parsed an identifier, then we expect to see a colon.");
        p->error_count += 1;
        return NULL;
    }
    Ast* type = parse_type(p);
    if (!type) {
        free(decl_ast);
        return NULL;
    }
    decl->type_info = type;

    if (try_eat(p, ':')) {
        decl->is_constant = true;
    } else if (try_eat(p, '=')) {
        decl->is_constant = false;
    } else if (try_eat(p, ';')) {
        return decl_ast;
    } else {
        printf("In declaration, we expect ':', '=' or ';' after type.\n");
        return NULL;
    }

    if (cur_token(p)->kind == '{') /*}*/ {
        if (decl->is_constant == false) {
            printf("Function can only be constant, so please use ':' instead of '='\n");
            p->error_count += 1;
            return NULL;
        }
        decl->value = parse_block_stmt(p);
    } else {
        decl->value = parse_expr(p);
        if (try_eat(p, ';') == false) {
            printf("We have reached the end of a normal declaration, so we expect to see a ';'.\n");
            return NULL;
        }
    }

    return decl_ast;
}

Ast_Array parse(Token_Array tokens) {
    Ast_Array asts = {0};
    Parser p = new_parser(tokens);
    while (p.index < p.tokens.count) {
        Token* tok = cur_token(&p);
        if (tok == NULL) {
            printf("Consumed all given tokens at parsing phase.\n");
            break;
        }
        if (tok->kind != IDENT) {
            fprintf(stderr, "Expected an identifier at the start of a declaration.\n");
            break;
        }

        int start = p.index;
        Ast* decl = parse_decl(&p);
        if (!decl || p.index <= start) break;
        ast_array_add(&asts, decl);
    }
    return asts;
}

int main(void) {
    printf("Hello from parser.\n");
    return 0;
}
