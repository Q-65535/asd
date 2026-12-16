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
    Ast* left;
    Ast* right;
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
        Ast_Array block;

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
} Parser;


Ast* parse_decl(Parser* p);

Token* cur_token(Parser* p) {
    if (p->index >= p->tokens.count) {
        return NULL;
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

bool try_eat(Parser* p, TokenKind kind) {
    if (cur_token(p)->kind == kind) {
        advance_token(p);
        return true;
    } else {
        return false;
    }
}

Ast_Array parse(Token_Array tokens) {
    Ast_Array asts = {0};
    Parser p = {tokens, 0, 0};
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
        ast_array_add(&asts, decl);
    }
    return asts;
}

bool is_primitive_type_token(Token* t) {
    return (t->kind > PRIMITIVE_TYPE_BEGIN && t->kind < PRIMITIVE_TYPE_END);
}

Ast* parse_func_type(Parser* p) {
    return NULL;
}

Ast* parse_type(Parser* p) {
    Ast* ast = calloc(1, sizeof(Ast));
    Token* begining_token = cur_token(p);
    if (is_primitive_type_token(begining_token)) {
        ast->kind = primitive_;
        ast->content.primitive_type = begining_token->kind;
        return ast;
    } else if (begining_token->kind = '(') {
        advance_token(p);
        ast->kind = func_;
        
        // Parse parameters
        Ast_Array params = {0};
        while (1) {
            Ast* decl = parse_decl(p);
            ast_array_add(&params, decl);
            if (try_eat(p, ',')) {
                advance_token(p);
            } else if (try_eat(p, ')')) {
                break;
            } else {
                printf("We parsed a parameter, after that we expect to see ',' or ')'.\n");
                p->error_count += 1;
                return NULL;
            }
        }
        ast->content.func_type.params = params;

        if (try_eat(p, RIGHT_ARROW) == false) {
            printf("We parsed a parameter list, after that we expect to see '->'.\n");
            p->error_count += 1;
        }

        ast->content.func_type.return_type = parse_type(p);
        return ast;
    } else {
        printf("Currenly only support primitve type and function type.\n");
        return NULL;
    }
}

Ast* parse_block_stmt(Parser* p) {
    return NULL;
}

Ast* parse_expr(Parser* p) {
    return NULL;
}

// Position: struct: {x: i32; b: i32}
// var_1: i32 = 5;
// const_1: i32: 12;
// func_1 : (param_1: i32, param_2: i16) -> i32 : {...}
Ast* parse_decl(Parser* p) {
    Ast* ast = calloc(1, sizeof(Ast));
    ast->kind = decl_;
    Decl* decl = &ast->content.decl;

    if (cur_token(p)->kind != IDENT) {
        printf("expect to see an identifier at the start of a declaration.\n");
        p->error_count += 1;
        return NULL;
    }
    decl->ident = *cur_token(p);
    advance_token(p);

    if (try_eat(p, ':') == false) {
        printf("We have parsed a identifier, then we expect to see a colon.");
        p->error_count += 1;
        return NULL;
    }
    advance_token(p);
    Ast* type = parse_type(p);
    if (type == NULL) {
        return NULL;
    }
    decl->type_info = type;

    if (try_eat(p, ':')) {
        decl->is_constant = true;
    } else if (try_eat(p, '=')) {
        decl->is_constant = false;
    } else {
        goto end_semicolon_check;
    }

    if (cur_token(p)->kind == '{') {    // dummy '}'
        if (decl->is_constant == false) {
            printf("Function can only be constant, so please use ':' instead of '='\n");
            p->error_count += 1;
            return NULL;
        }
        decl->value = parse_block_stmt(p);
    } else {
        decl->value = parse_expr(p);
    }

    end_semicolon_check:
    if (try_eat(p, ';') == false) {
        printf("We have reached the end of a declaration, so we expect to see a ';'.\n");
        return NULL;
    }

    return ast;
}

int main(void) {
    printf("Hello from parser.\n");
    return 0;
}
