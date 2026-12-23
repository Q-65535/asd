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

typedef struct Type_Spec Type_Spec;
typedef struct Decl Decl;
typedef struct Stmt Stmt;
typedef struct Expr Expr;
typedef Array(Decl*) Decl_PArray;
typedef Array(Stmt*) Stmt_PArray;
typedef Array(Type_Spec*) Type_Spec_PArray;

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
    Expr* lhs;
    Expr* rhs;
} Binary;

typedef struct {
    Location loc; // WTF
    String name;
} Ident;

typedef struct {
    // Use array view?
    Decl_PArray params;
    Type_Spec* return_type;
    Stmt_PArray body;
    String unique_name; // Filled in analyze phase.
} Func_Literal;

typedef enum {
    binary__,
    raw_integer__,
    ident__,
    func_litral__,
} Expr_Kind;

struct Expr {
    Location loc;
    Expr_Kind kind;
    union {
       String ident;
       Binary *binary;
       int num;
       Func_Literal* func;
    };
};

typedef enum {
    func__,
    primitive__,
    pointer__,
    named__,
} Type_Spec_Kind;

typedef struct {
    Type_Spec_PArray param_types;
    Type_Spec* return_type;
} Func_Type_Spec;

struct Type_Spec {
    Location loc;
    Type_Spec_Kind kind;
    union {
        TokenKind primitive;
        Func_Type_Spec* func;
        Type_Spec* pointee;
        String name;
    };
};

struct Decl {
    Ident ident;
    Type_Spec *type_spec;
    bool is_constant;
    Expr* init_value;
};


typedef enum {
    assign__,
    if_stmt__,
    while_stmt__,
    decl_stmt__,
    block_stmt__,
} Stmt_Kind;

struct Stmt {
    Location loc;
    Stmt_Kind kind;
    union {
        Assign* assign;
        If* if_stmt;
        While* while_stmt;
        Decl* decl_stmt;
        // @Smell: Maybe we can use an array view here to represent block stmt?
        // Since once a block is constructed, it won't change in the future?
        // Note: An array view is just a fixed size array; you can "view" it
        // but can't change it (or at least it is desiged to be so).
        Stmt_PArray block_stmt;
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

typedef enum {
    num_,
    symbol_,
} Const_Kind;

typedef struct Const Const;
struct Comptime_Value {
    Const_Kind kind;
    union {
        int num;
        String addr_symbol;
    };
};

typedef struct Entity Entity;
typedef Array(Entity*) Entity_PArray;
struct Entity {
    Type* ty;

    bool is_local;
    bool is_const;

    int offset; // The offset in stack if it is a local variable.


    Comptime_Value value;
};

typedef struct {
    String name;
    // @Smell: Maybe we can just add another entity array?
    // But that will cause more duplicate code...
    Entity_PArray params; // Entity pointers
    Decl_PArray body;
    int stack_size;
} Func;

typedef struct {
    String name;
    Type* ty;
    // We haven't consider non-small data yet.
    // Currently the data is either a concrete number
    // or an address symbol pointing refer to other position.
    Comptime_Value value;
} Data;

struct Program {
    Func_PArray* func_arr;
    Data_PArray* data_arr;
}

typedef Array(Func*) Func_PArray;
typedef Array(Data*) Data_PArray;
typedef Array(void) Generic_Array;


void grow_array(void* arr, int element_size);