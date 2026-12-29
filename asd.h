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
typedef struct Entity Entity;   //@Rant: Forward declaration is so fucking annoying!!!
typedef struct Type Type;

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
    Stmt* body; // @Naming: rename to then
} While;

typedef struct {
    TokenKind op;
    Expr* lhs;
    Expr* rhs;
} Binary;

typedef struct { // @Name: This should be called Declarator.
    Location loc;
    String name;
} Ident;

typedef struct {
    // Use array view?
    Decl_PArray params;
    Type_Spec* return_type; // @Naming: Rename to return_type_spec.
    Stmt_PArray body;
    String unique_name; // Filled in analyze phase.
} Func_Literal;

typedef enum {
    binary__,
    raw_integer__,
    ident__,
    func_literal__,
} Expr_Kind;

typedef struct Ident_Expr Ident_Expr;
// @Temporary: This really should be just called Ident.
// Currently Ident is used in declaration; we will rename that to declarator.
struct Ident_Expr {
    String name;
    Entity* entity; // Filled in analyze phase.
};

struct Expr {
    Location loc;
    Expr_Kind kind;
    union {
       Ident_Expr* ident;
       Binary *binary;
       int num;
       Func_Literal* func; //@Naming: Rename to func_lit
    };
    Type* ty; // Filled in analyze phase.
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
    Entity* entity; // Filled in analyze phase.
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
typedef struct Type Type;
typedef struct Func Func;
typedef struct Comptime_Value Comptime_Value;
typedef struct Data Data;
typedef struct Program Program;
typedef Array(Func*) Func_PArray;
typedef Array(Data*) Data_PArray;
typedef Array(void) Generic_Array;
typedef Array(Type*) Type_PArray;
typedef Array(char) String_Builder;

typedef enum {
  ty_i8_,
  ty_i16_,
  ty_i32_,
  ty_pointer_,
  ty_func_,
  ty_array_,
  ty_struct_,
  ty_void_,
} TypeKind;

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
    Type_PArray param_types; // Types
    Type* return_type;
};

typedef enum {
    num_,
    symbol_,
} Value_Kind;

struct Comptime_Value {
    Value_Kind kind;
    union {
        int num;
        String addr_symbol;
    };
};

typedef Array(Entity*) Entity_PArray;
struct Entity {
    // @Temporary: This name is just for the purpose of
    // searching entity by identifier name; thus, this name
    // shall be same as the identifier that binds to
    // this entity.
    // This field exists only because our current way of searching
    // entity by an identifier name is just iterating an array of
    // entities and compare each of their name. In the future, we
    // can use hashmap for faster searching; and at that time, this
    // field can go away.
    String name;
    Type* ty;

    bool is_local;
    bool is_const;

    int offset; // The offset in stack if it is a local variable.


    Comptime_Value value;
};

struct Func {
    String name;
    // @Smell: Maybe we can just add another entity array?
    // But that will cause more duplicate code...
    Entity_PArray params; // Entity pointers
    Stmt_PArray body;
    int stack_size;
};

struct Data {
    String name;
    Type* ty;
    bool is_initialized;
    // We haven't consider non-small data yet.
    // Currently the data is either a concrete number
    // or an address symbol refer to other position.
    Comptime_Value value;
};

struct Program {
    Func_PArray func_arr;
    Data_PArray data_arr;
};

typedef struct Scope Scope;
struct Scope {
    Scope* outer;
    Entity_PArray entities;
};

typedef struct Func_Analyzer Func_Analyzer;
struct Func_Analyzer {
    Type* cur_return_type;
    int cur_offset;
    Scope* scope;
    Entity_PArray local_vars;
};



extern Program program;
extern int unique_func_index;
extern String_Builder asm_code;

Token_Array lex(char* src);
Decl_PArray parse(Token_Array tokens);
void analyze_program(Decl_PArray decls);
void codegen(void);

extern Type i8_type;
extern Type i16_type;
extern Type i32_type;

void grow_array(void* arr, int element_size);
Comptime_Value analyze_const_expr(Scope* sc, Expr* expr);
Type* analyze_func_literal(Func_Literal* func_lit);
void analyze_block(Func_Analyzer* fa, Stmt_PArray block);
int align(int num, int align);
_Noreturn void report_semantic_error(Location loc, const char* fmt, ...);
void gen_addr(Expr* expr);
