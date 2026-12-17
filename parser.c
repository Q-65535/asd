#include<stdio.h>
#include<stdlib.h>
#include<stdbool.h>
#include <stdarg.h>
#include "asd.h"

typedef enum {
    program_ = 1,
    decl_,

    /*-----------type_begin--------------*/type_begin_,
    primitive_,
    func_,
    struct_,
    named_type_,
    pointer_,
    /*-----------type_end--------------*/type_end_,


    /*-----------stmt_begin--------------*/stmt_begin_,
    assign_,
    while_,
    if_,
    block_,
    /*-----------stmt_end--------------*/stmt_end_,


    /*-----------expr_begin--------------*/expr_begin_,
    binary_,
    raw_integer_,
    ident_,
    /*-----------expr_begin--------------*/expr_end_,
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
    // @Smell: Use pointer?
    Token ident;
    Ast* type_info;
    int star_count;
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
        Ast* pointee;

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
        int num;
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

Ast* parse_type(Parser* p);

// Parse name: type. The caller consumes ',' or ')'.
Ast* parse_param(Parser* p) {
    Token name_tok = *cur_token(p);
    if (!try_eat(p, IDENT)) {
        report_syntax_error(name_tok.loc, "Expected a parameter name here.\n");
    }
    if (!try_eat(p, ':')) {
        report_syntax_error(cur_token(p)->loc, "After parameter name, expected to see ':' here.\n");
    }

    Ast* type = parse_type(p);

    Ast* param = calloc(1, sizeof *param);
    param->kind = decl_;
    param->content.decl.ident = name_tok;
    param->content.decl.type_info = type;
    return param;
}

Ast* parse_type(Parser* p) {
    Ast* base_type_ast = calloc(1, sizeof(Ast));
    Token* token = cur_token(p);
    if (is_primitive_type_token(token)) {
        base_type_ast->kind = primitive_;
        base_type_ast->content.primitive_type = token->kind;
        advance_token(p);
    } else if (token->kind == STRUCT) {
        base_type_ast->kind = struct_;
        report_syntax_error(token->loc, "TODO: Struct type to be implemented!!");
        // @Incomplete: ast->content.
        advance_token(p);
    } else if (token->kind == IDENT) {
        base_type_ast->kind = named_type_;
        base_type_ast->content.ident = token->ident;
        advance_token(p);
    } else if (try_eat(p, '(')) {
        base_type_ast->kind = func_;
        Func_Type* func = &base_type_ast->content.func_type;
        if (!try_eat(p, ')')) {
            do {
                Ast* param = parse_param(p);
                ast_array_add(&func->params, param);
            } while (try_eat(p, ','));

            if (!try_eat(p, ')')) {
                report_syntax_error(cur_token(p)->loc, "Expected ',' or ')' after parameter.\n");
            }
        }
        if (!try_eat(p, RIGHT_ARROW)) {
            report_syntax_error(cur_token(p)->loc, "Expected '->' after parameter list.\n");
        }
        func->return_type = parse_type(p);
    } else {
        report_syntax_error(token->loc, "Unable to parse type here.");
    }

    // Deal with pointers.
    Ast* cur_type_ast = base_type_ast;
    while (try_eat(p, '*')) {
        Ast* pointer_type_ast = calloc(1, sizeof(Ast));
        pointer_type_ast->kind = pointer_;
        pointer_type_ast->content.pointee = cur_type_ast;
        cur_type_ast = pointer_type_ast;
    }
    return cur_type_ast;
}

Ast* parse_expr(Parser* p) {
    if (INTEGER == cur_token(p)->kind) {
        // @TODO: Semantic compress
        Ast* expr = calloc(1, sizeof(Ast));
        expr->kind = raw_integer_;
        expr->content.num = cur_token(p)->num;
        advance_token(p);
        return expr;
    } else if (IDENT == cur_token(p)->kind) {
        // @TODO: Semantic compress
        Ast* expr = calloc(1, sizeof(Ast));
        expr->kind = ident_;
        expr->content.ident = cur_token(p)->ident;
        advance_token(p);
        return expr;
    } else {
        report_syntax_error(cur_token(p)->loc, "Unable to parse expr here.");
    }
}

Ast* parse_stmt(Parser* p) {
    Token* start_token = cur_token(p);
    switch (start_token->kind) {
        // @Wrong: Assignment statement does not always start with an
        // identifier, it can be an expression.
        case IDENT: {
            Ast* stmt = calloc(1, sizeof(Ast));
            stmt->kind = assign_;
            Ast* lhs = calloc(1, sizeof(Ast));
            lhs->kind = ident_;
            lhs->content.ident = start_token->ident;
            advance_token(p);

            if (try_eat(p, '=') == false) {
                report_syntax_error(cur_token(p)->loc, "Expect to see '=' in assignment.\n");
            }
            Ast* rhs = parse_expr(p);
            if (try_eat(p, ';') == false) {
                report_syntax_error(cur_token(p)->loc, "Expect to see ';' at the end of statement.\n");
            }
            stmt->content.assign.lhs = lhs;
            stmt->content.assign.rhs = rhs;
            return stmt;
            break;
        }
        case WHILE: {
            Ast* stmt = calloc(1, sizeof(Ast));
            stmt->kind = while_;
            break;
        }
        case IF: {
            Ast* stmt = calloc(1, sizeof(Ast));
            stmt->kind = if_;
            break;
        }
        case '{':/*}*/ {
            Ast* stmt = calloc(1, sizeof(Ast));
            stmt->kind = block_;
            break;
        }
        default: {
            report_syntax_error(cur_token(p)->loc, "Unable to parse statement here.\n");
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
    do {
        if (cur_token(p)->kind == EOF_TOKEN) {
            report_syntax_error(cur_token(p)->loc, "Expected '}' before end of file.");
        }
        int start = p->index;
        Ast* stmt = parse_stmt(p);
        if (p->index <= start) {
            report_syntax_error(cur_token(p)->loc, "Compiler bug: parsed 0 length statement.");
        }
        ast_array_add(&block_stmt->content.block_stmt, stmt); // {
    } while (!try_eat(p, '}'));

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
        report_syntax_error(cur_token(p)->loc, "expect to see an identifier at the start of a declaration.\n");
    }
    decl->ident = *cur_token(p);
    advance_token(p);

    if (try_eat(p, ':') == false) {
        report_syntax_error(cur_token(p)->loc, "We have parsed an identifier, then we expect to see a colon.");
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
        report_syntax_error(cur_token(p)->loc, "In declaration, we expect ':', '=' or ';' after type.\n");
    }

    // @Incomplete: We haven't condier struct or union yet; they use { } too.
    if (cur_token(p)->kind == '{') /*}*/ {
        if (decl->type_info->kind != func_) {
            report_syntax_error(cur_token(p)->loc, "Expected a function type before function body.");
        }
        decl->value = parse_block_stmt(p);
    } else {
        decl->value = parse_expr(p);
        if (try_eat(p, ';') == false) {
            report_syntax_error(cur_token(p)->loc, "We have reached the end of a normal declaration, so we expect to see a ';'.\n");
        }
    }

    return decl_ast;
}

Ast_Array parse(Token_Array tokens) {
    Ast_Array asts = {0};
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
