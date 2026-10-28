//
// Created by mbabu on 10/17/26.
//

#ifndef IFJ26_PARSER_H
#define IFJ26_PARSER_H

#include "scanner.h"

typedef struct {
    Scanner* scanner;
    Token current_token;
    Token previous_token;
    String token_attribute;
} Parser;

typedef char* Expr;

#endif //IFJ26_PARSER_H
