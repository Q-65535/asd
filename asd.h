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

typedef struct {
    Token* tokens;
    int count;
    int capacity;
} Token_Array;