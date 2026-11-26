/**
 * @brief Hlavickovy subor pre lexikalnu analyzu
 * @date 01.10. 2026
 * @authors TBD
 */

#ifndef SCANNER_H
#define SCANNER_H

#include "str_manage.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum { E_LEADING_TAB, E_INVALID_CHARACTER, E_INVALID_INTERPOLATION } LexerError;

typedef struct {
    const char *keyword;
    int token;
} Table;

typedef struct {
    size_t line;
    size_t column;
    size_t indent;
    bool starts_line;
    bool newline_before;
    bool space_before;
} ScannerTokenInfo;

typedef struct {
    FILE *input;
    bool line_has_token;
    size_t line;
    size_t column;
    size_t previous_line;
    size_t previous_column;
    size_t indent;
    bool at_line_start;
    bool leading_tab;
    bool pending_newline;
    bool pending_space;
    bool has_pushback;
    int pushback;
    bool pending_dot;
    ScannerTokenInfo dot_token;
    int token_count;
    ScannerTokenInfo token;
    LexerError error_type;
} Scanner;

typedef enum {
    T_DOUBLE_EQUAL,
    T_ERROR,
    T_EQUAL,
    T_NOT_EQUAL,
    T_RIGHT_BEAK_EQUAL,
    T_RIGHT_BEAK,
    T_LEFT_BEAK_EQUAL,
    T_LEFT_BEAK,
    T_COLON,
    T_SEMICOLON,
    T_COMMA,
    T_RIGHT_BRACKET,
    T_LEFT_BRACKET,
    T_MINUS,
    T_PLUS,
    T_DIVIDE,
    T_MULTIPLY,
    T_NUMBER,
    T_ZERO,
    T_DOUBLE,
    T_IDENTIFICATOR,
    T_COMMENT,
    T_EMBEDDED_COMMENT,
    T_STRING,
    T_LONG_STRING,
    T_MAIN_ANNOTATION,
    T_SIGN,
    T_PROLOG,
    KW_DEF,
    KW_DO,
    KW_DOUBLE,
    KW_ELSE,
    KW_IF,
    KW_IMPORT,
    KW_INT,
    KW_STRING,
    KW_THEN,
    KW_UNIT,
    KW_VAL,
    KW_VAR,
    KW_WHILE,
    KW_RETURN,
    KW_MAIN,
    T_EOL,
    T_EOF,
    T_DOT,
    T_INTERNAL_ERROR,
    T_INTERP_STRING,     // s"..." -> surovy obsah bez spracovania escape sekvencii a '$'
    T_INTERP_LONG_STRING, // s"""...""" -> surovy obsah
    T_NOT,                // ! (BOOLTHEN)
    T_AND,                // && (BOOLTHEN)
    T_OR,                 // || (BOOLTHEN)
    KW_TRUE,
    KW_FALSE,
    KW_BOOLEAN
} Token;

enum State {
    START,
    NUM_ZERO,
    NUMBER,
    UNDERSCORE_NUMBER,
    DOT_START,
    DOUBLE_START,
    DOUBLE,
    EXPONENT_START,
    EXPONENT_SIGN,
    EXPONENT,
    DOUBLE_SUFFIX,
    COMMENT,
    LINE_COMMENT,
    EMBEDDED_COMMENT,
    COMMENT_SLASH,
    COMMENT_STAR,
    COMMENT_TAIL,
    IDENTIFICATOR,
    ESCAPE,
    STRING_START,
    STRING_LITERAL,
    TWO_QOUTE_STRING,
    LONG_STRING_LITERAL,
    UNIT,
    PROLOG,
    S_RIGHT_BEAK,
    S_LEFT_BEAK,
    S_NOT,
    S_AMPERSAND,
    S_PIPE,
    S_EQUAL,
    S_MINUS,
};

void scanner_init(Scanner *, FILE *);
int get_token(Scanner *, String *);
extern const Table keywords[];
Token keyword_finder(const char *a);
char *token_to_text(Token token);

#endif
