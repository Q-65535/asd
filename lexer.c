#include<stdio.h>
#include<stdlib.h>
#include<stdbool.h>
#include <stdarg.h>
#include "asd.h"

typedef struct {
    char* cur;
    int row, col; // starting from 0.
} Lexer;

bool advance_char(Lexer* lexer) {
    if (*lexer->cur == '\0') {
        printf("Unable to advance char because we are at the end of input.\n");
        return false;
    }
    if (*lexer->cur == '\n') {
        lexer->row += 1;
        lexer->col = 0;
    } else {
        lexer->col += 1;
    }
    lexer->cur += 1;
    return true;
}

char cur_char(Lexer* lexer) {
    return *lexer->cur;
}

char peek_char(Lexer* lexer) {
    if (*lexer->cur == '\0' || *(lexer->cur + 1) == '\0') {
        return -1;
    } else {
        return *(lexer->cur+1);
    }
}

_Noreturn void report_lex_error(Lexer* lexer, const char* fmt, ...) {
    fprintf(stderr, "%d:%d: Lex error: ", lexer->row+1, lexer->col+1);
    va_list args;
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
    fprintf(stderr, "\n");
    exit(EXIT_FAILURE);
}

bool token_array_add(Token_Array* arr, Token t) {
    if (arr->count == arr->capacity) {
        int enlarged_capacity = (arr->capacity+1)*2;
        void* data = realloc(arr->tokens, sizeof(Token) * enlarged_capacity);
        if (data == NULL) {
            printf("Unable to realloc when trying to enlarge the token array.\n");
            return false;
        }
        arr->tokens = data;
        arr->tokens[arr->count] = t;
        arr->count += 1;
        arr->capacity = enlarged_capacity;
    } else {
        arr->tokens[arr->count] = t;
        arr->count += 1;
    }
    return true;
}

bool is_hex_digit(char c) {
    if (c >= '0' && c <= '9') return true;
    if (c >= 'A' && c <= 'F') return true;
    if (c >= 'a' && c <= 'f') return true;

    return false;
}

int read_number(Lexer* lexer) {
    int base = 10;
    int num = 0;
    if (*lexer->cur == '0' && peek_char(lexer) == 'x') {
        base = 16;
        advance_char(lexer);
        advance_char(lexer);
        if (!is_hex_digit(cur_char(lexer))) {
            report_lex_error(lexer, "0x must be followed by hex digit!");
        }
    }

    if (base == 10) {
        while (1) {
            char c = *lexer->cur;
            int cur_digit = 0;
            if (c >= '0' && c <= '9') {
                cur_digit = c - '0';
            } else {
                break;
            }
            num *= base;
            num += cur_digit;
            advance_char(lexer);
        }
    }

    if (base == 16) {
        while(1) {
            char c = *lexer->cur;
            int cur_digit = 0;
            if (c >= '0' && c <= '9') {
                cur_digit = c - '0';
            } else if (c >= 'A' && c <= 'F') {
                cur_digit = c - 'A' + 10;
            } else if (c >= 'a' && c <= 'f') {
                cur_digit = c - 'a' + 10;
            } else {
                break;
            }
            num *= base;
            num += cur_digit;
            advance_char(lexer);
        }
    }

    return num;
}

bool is_letter(char c) {
    if (c >= 'A' && c <= 'Z') return true;
    if (c >= 'a' && c <= 'z') return true;
    if (c == '_') return true;

    return false;
}

String read_ident(Lexer* lexer) {
    String ident = {0};
    ident.text = lexer->cur;
    int size = 0;
    while (1) {
        char c = *lexer->cur;
        if (is_letter(c) || (c >= '0' && c <= '9')) {
            size += 1;
            advance_char(lexer);
        } else {
            break;
        }
    }
    ident.size = size;
    return ident;
}

bool compare_String_to_raw_string(String s, char* raw_s) {
    int i = 0;
    for (; i < s.size; i++) {
        if (raw_s[i] == '\0')      return false;
        if (s.text[i] != raw_s[i]) return false;
    }
    // After determined that the text is equal at this point,
    // we need to make sure that their lengths are the equal.
    if (raw_s[i] != '\0') return false;

    return true;
}

// @Speed
// @Speed
// @Speed
// @Speed: This is kinda ugly and slow right now!!
// We can use hashmap to store keywords for faster lookup.
TokenKind try_resolve_keyword(String ident) {
    if (compare_String_to_raw_string(ident, "if")) return IF;
    if (compare_String_to_raw_string(ident, "else")) return ELSE;
    if (compare_String_to_raw_string(ident, "while")) return WHILE;
    if (compare_String_to_raw_string(ident, "i8")) return I8;
    if (compare_String_to_raw_string(ident, "i16")) return I16;
    if (compare_String_to_raw_string(ident, "i32")) return I32;
    if (compare_String_to_raw_string(ident, "struct")) return STRUCT;

    return NONE;
}

// @Incomplete: The parameter should be file name because
// if we report a compiler error, we need to know what file the error is in.
Token_Array lex(char* src) {
    Lexer lexer = {0};
    lexer.cur = src;
    Token_Array token_array = {0};
    while (*lexer.cur != '\0') {
        Token tok = {0};
        tok.loc.start_row = lexer.row;
        tok.loc.start_col = lexer.col;

        if (is_letter(*lexer.cur)) {
            String ident = read_ident(&lexer);
            TokenKind keyword_kind = try_resolve_keyword(ident);
            if (keyword_kind != NONE) {
                tok.kind = keyword_kind;
            } else {
                tok.kind = IDENT;
                tok.ident = ident;
            }
        } else {
            switch (*lexer.cur) {
                case '\n':
                case ' ':
                case '\t':
                case '\r':
                    advance_char(&lexer);
                    continue;
                case ';':
                case ':':
                case ',':
                case '(':
                case ')':
                case '[':
                case ']':
                case '{':
                case '}':
                case '=':
                case '*':
                    tok.kind = *lexer.cur;
                    advance_char(&lexer);
                    break;
                case '+':
                    tok.kind = '+';
                    advance_char(&lexer);
                    break;
                case '-':
                    advance_char(&lexer);
                    if (cur_char(&lexer) == '>') {
                        tok.kind = RIGHT_ARROW;
                        advance_char(&lexer);
                    } else {
                        tok.kind = '-';
                    }
                    break;
                case '0': case '1': case '2': case '3': case '4':
                case '5': case '6': case '7': case '8': case '9':
                    tok.kind = INTEGER;
                    int num = read_number(&lexer);
                    tok.num = num;
                    break;
                default:
                    report_lex_error(&lexer, "unknown character: %c.\n", *lexer.cur);
                    break;
            }
        }


        if (lexer.col == 0) {
            tok.loc.end_row = lexer.row - 1;
            // @Incomplete: Determine the end column.
            // Maybe we can store previous row and col in lexer struct?
            tok.loc.end_col = 0;
        } else {
            tok.loc.end_row = lexer.row;
            tok.loc.end_col = lexer.col - 1;
        }
        token_array_add(&token_array, tok);
    }
    return token_array;
}
