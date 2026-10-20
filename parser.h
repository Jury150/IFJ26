//
// Created by mbabu on 10/17/26.
//

#ifndef IFJ26_PARSER_H
#define IFJ26_PARSER_H

#include "scanner.h"

typedef struct {
    Token* tokens;
    int token_count;
    int current;
} Parser;

Parser* parser_init(Token* tokens, int token_count);
void parser_free(Parser* parser);

#endif //IFJ26_PARSER_H
