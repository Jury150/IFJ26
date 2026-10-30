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
static int parser_init(Parser* parser, Scanner* scanner, String* attribute);
static Token consume(Parser* parser);
static bool check(const Parser* parser, Token expected_token);
static bool match(Parser* parser, Token expected_token);
static int expect(Parser *parser, Token expected_token);

#endif //IFJ26_PARSER_H
