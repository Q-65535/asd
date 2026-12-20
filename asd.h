#define Array(T) \
struct { \
    int count; \
    int capacity; \
    T* items; \
}



// ---------------------------------------------------------
// -------------------Lexcal stuff--------------------------
// ---------------------------------------------------------
typedef enum {
    NONE,
    // ASSIGN,
    // PLUS,


    ERROR = 255,
    INTEGER,
    IDENT,

    // Symbols
    // @TODO: to be implemented.
    RIGHT_ARROW,


    // ---------------------------Keywords--------------------------------
    IF, ELSE, WHILE,
    STRUCT,
    PRIMITIVE_TYPE_BEGIN,
    I8, I16, I32,
    PRIMITIVE_TYPE_END,
    // ---------------------------Keywords--------------------------------

    EOF_TOKEN,

} TokenKind;

typedef struct {
    char* text;
    int size;
} String;

typedef struct {
    int start_row, start_col;
    int   end_row,   end_col;
} Location;

typedef struct {
    TokenKind kind;
    Location loc;
    String ident;
    int num;
} Token;

typedef Array(Token) Token_Array;







// ---------------------------------------------------------
// -------------------Syntax stuff--------------------------
// ---------------------------------------------------------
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
typedef Array(Ast*) Ast_Array;

typedef struct {
    // Use array view?
    Ast_Array params;
    Ast* return_type;
} Func_Type;

typedef struct {
    Expr* lhs;
    Expr* rhs;
} Assign;

typedef struct {
    Expr* cond;
    Stmt* then;
    Stmt* otherwise;
} If;

typedef struct {
    Expr* cond;
    Stmt* body;
} While;

typedef struct {
    TokenKind op;
    Ast* lhs;
    Ast* rhs;
} Binary;

typedef struct {
    Location loc;
    String name;
} Ident;

typedef struct {
    // Use array view?
    Decl_Array params;
    Type_Spec return_type;
    Stmt_Array body;
} Func_Literal;

typedef enum {
    binary__,
    raw_integer__,
    ident__,
    func_litral_,
} Expr_Kind;

typedef struct Expr Expr;
struct Expr {
    Location loc;
    Expr_Kind kind;
    union {
       String ident;
       Binary* binary;
       int num;
       Func_Literal* func;
    };
}

typedef enum {
    func__;
    primitive__;
    pointer__;
} Type_Spec_Kind;

typedef struct Type_Spec Type_Spec;
typedef struct {
    Type_Spec_Array param_types;
    Type_Spec return_type;
} Func_Type_Spec;

typedef Array(Type_Spec_Array) Type_Spec_Array;
struct Type_Spec {
    Location loc;
    Type_Spec_Kind kind;
    union {
        TokenKind primitive;
        Func_Type_Spec* func;
        Type_Spec* pointee;
    };
};

typedef struct {
    Ident ident;
    Type_Spec type_spec;
    bool is_constant;
    Expr* init_value;
} Decl;

typedef Array(Decl) Decl_Array;

typedef struct {
    Location loc;
    Stmt_Kind kind;
    union {
        Assign assign;
        If if_stmt;
        While while_stmt;
        Decl decl_stmt;
    };
} Stmt;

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
    };
};








// ---------------------------------------------------------
// -------------------Semantic stuff------------------------
// ---------------------------------------------------------
typedef enum {
  ty_i8_,
  ty_i16_,
  ty_i32_,
  ty_pointer_,
  ty_func_,
  ty_array_,
  ty_struct_,
} TypeKind;

typedef struct Type Type;
typedef Array(Type) Type_Array;
struct Type {
    TypeKind kind;
    int size;
    int align;

    // @WasteSpace:
    // @Temporary: I'm tired of adding union of structs for
    // different types; I just declare the field directly.
    // pointer type field
    Type* base;

    // Function type fields
    Type_Array param_types; // Types
    Type* return_type;
};

typedef struct Entity Entity;
typedef Array(Entity*) Entity_Array;
struct Entity {
    String name;
    Type* ty;
    int offset; // The offset in stack if it is a local variable.
};

typedef struct {
    String name;
    // @Smell: Maybe we can just add another entity array?
    // But that will cause more duplicate code...
    Entity_Array params; // Entity pointers
    Ast* body;
    int stack_size;
} Func;

typedef Array(Func) Func_Array;
typedef Array(void) Generic_Array;


void grow_array(void* arr, int element_size);