#include<stdio.h>
#include<stdlib.h>
#include<stdbool.h>

typedef struct {
    Location loc;
    String name;
    // @Future: In the future we may add more complex type like struct
    // which cannot be identified by a token kind; in that case
    // we can use a union to identify either a primitive type by
    // TokenKind or a struct type name by String.
    // But for now, we just use the simplest form to do that.
    TokenKind type_spec;
    init: Expr;
} Decl;

typedef struct {
    Location loc;
    Stmt_Kind kind;

    union {
        Assign assign;
        If if_stmt;
        While while_stmt;
        Block block;
    } content;

} Stmt;

typedef struct {
    Expr* left;
    Expr* right;
} Assign;

typedef struct {
    Expr* cond;
    Stmt* then;
    Stmt* else;
} If;

typedef struct {
    Expr* cond;
    Stmt* body;
} While;

typedef struct {
    // We should use a Stmt_Array.
    Stmt** body;
} Block;


typedef struct {
    Location loc;
    Expr_Kind kind;

    union {
        Binary binary;
        int integer;
    }
} Expr;

typedef struct {
    TokenKind op;
    Expr* lhs;
    Expr* rhs;
} Binay;