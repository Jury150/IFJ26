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

int parser_init(Parser* parser, Scanner* scanner, String* attribute);
int parse_prolog(Parser* parser);
int parse_variable_definition(Parser* parser);

#endif //IFJ26_PARSER_H
