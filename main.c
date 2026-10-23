#include "parser.h"
#include <stdio.h>
#include <stdlib.h>

static const char *token_name(Token token) {
    switch (token) {
        case T_DOUBLE_EQUAL: return "T_DOUBLE_EQUAL";
        case T_ERROR: return "T_ERROR";
        case T_EQUAL: return "T_EQUAL";
        case T_NOT_EQUAL: return "T_NOT_EQUAL";
        case T_RIGHT_BEAK_EQUAL: return "T_RIGHT_BEAK_EQUAL";
        case T_RIGHT_BEAK: return "T_RIGHT_BEAK";
        case T_LEFT_BEAK_EQUAL: return "T_LEFT_BEAK_EQUAL";
        case T_LEFT_BEAK: return "T_LEFT_BEAK";
        case T_COLON: return "T_COLON";
        case T_SEMICOLON: return "T_SEMICOLON";
        case T_COMMA: return "T_COMMA";
        case T_RIGHT_BRACKET: return "T_RIGHT_BRACKET";
        case T_LEFT_BRACKET: return "T_LEFT_BRACKET";
        case T_MINUS: return "T_MINUS";
        case T_PLUS: return "T_PLUS";
        case T_DIVIDE: return "T_DIVIDE";
        case T_MULTIPLY: return "T_MULTIPLY";
        case T_NUMBER: return "T_NUMBER";
        case T_ZERO: return "T_ZERO";
        case T_DOUBLE: return "T_DOUBLE";
        case T_IDENTIFICATOR: return "T_IDENTIFICATOR";
        case T_COMMENT: return "T_COMMENT";
        case T_EMBEDDED_COMMENT: return "T_EMBEDDED_COMMENT";
        case T_STRING: return "T_STRING";
        case T_LONG_STRING: return "T_LONG_STRING";
        case T_MAIN_ANNOTATION: return "T_MAIN_ANNOTATION";
        case T_SIGN: return "T_SIGN";
        case T_PROLOG: return "T_PROLOG";
        case KW_DEF: return "KW_DEF";
        case KW_DO: return "KW_DO";
        case KW_DOUBLE: return "KW_DOUBLE";
        case KW_ELSE: return "KW_ELSE";
        case KW_IF: return "KW_IF";
        case KW_IMPORT: return "KW_IMPORT";
        case KW_INT: return "KW_INT";
        case KW_STRING: return "KW_STRING";
        case KW_THEN: return "KW_THEN";
        case KW_UNIT: return "KW_UNIT";
        case KW_VAL: return "KW_VAL";
        case KW_VAR: return "KW_VAR";
        case KW_WHILE: return "KW_WHILE";
        case KW_RETURN: return "KW_RETURN";
        case KW_MAIN: return "KW_MAIN";
        case T_EOL: return "T_EOL";
        case T_EOF: return "T_EOF";
        case T_DOT: return "T_DOT";
        case T_INTERNAL_ERROR: return "T_INTERNAL_ERROR";
        default: return "UNKNOWN_TOKEN";
    }
}

int main(void) {
    FILE *input = fopen("input.txt", "r");
    if (input == NULL) {
        perror("input.txt");
        return 1;
    }

    Scanner scanner;
    scanner_init(&scanner, input);

    Parser parser = {
        .scanner = &scanner,
        .current = 0,
        .tokens = NULL
    };

    String text;
    if (strInit(&text) != 0) {
        fclose(input);
        return 1;
    }

    size_t capacity = 16;
    parser.tokens = malloc(capacity * sizeof(*parser.tokens));
    if (parser.tokens == NULL) {
        perror("malloc");
        strFree(&text);
        fclose(input);
        return 1;
    }

    int result = 0;
    while (1) {
        Token token = (Token)get_token(&scanner, &text);
        if ((size_t)parser.current == capacity) {
            capacity *= 2;
            Token *grown = realloc(parser.tokens, capacity * sizeof(*parser.tokens));
            if (grown == NULL) {
                perror("realloc");
                result = 1;
                break;
            }
            parser.tokens = grown;
        }
        parser.tokens[parser.current++] = token;

        if (token == T_EOF) {
            break;
        }
        if (token == T_ERROR || token == T_INTERNAL_ERROR) {
            result = 1;
            break;
        }
    }

    for (int i = 0; i < parser.current; i++) {
        printf("%d: %s\n", i + 1, token_name(parser.tokens[i]));
    }

    free(parser.tokens);
    strFree(&text);
    fclose(input);
    return result;
}
