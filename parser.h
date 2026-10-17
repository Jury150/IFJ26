//
// Created by mbabu on 10/17/26.
//

#ifndef IFJ26_PARSER_H
#define IFJ26_PARSER_H

#include "scanner.h"

typedef struct {
    Scanner* scanner;
    Token current_token;
    String s;
} Parser;

void parser_init(Parser* parser, Scanner* scanner);
int parse_program(Parser* parser);

#endif //IFJ26_PARSER_H
