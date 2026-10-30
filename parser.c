//
// Created by mbabu on 10/17/26.
//

#include "parser.h"
#include "scanner.h"

/*
 * 1. expression
   2. equality: ==, !=
   3. comparison: <=, <, =>, >
   4. term: +, -
   5. factor: *, /
   6. unary: -
   7. primary, bool
 */

static int parser_init(Parser* parser, Scanner* scanner, String* attribute) {
    parser->scanner = scanner;
    parser->token_attribute = *attribute;
    parser->previous_token = T_ERROR;
    parser->current_token = (Token)get_token(scanner, attribute);
    
    return parser->current_token == T_INTERNAL_ERROR ? 1 : 0;
}

//
static Token consume(Parser* parser) {
    Token consumed_token = parser->current_token;
    parser->previous_token = consumed_token;

    if (consumed_token != T_EOF && consumed_token != T_ERROR && consumed_token != T_INTERNAL_ERROR) {
        parser->current_token = (Token)get_token(parser->scanner, &parser->token_attribute);
    }

    return consumed_token;
}

// kontroluje nacitany token s ocakavanym
static bool check(const Parser* parser, Token expected_token) {
    return parser->current_token == expected_token;
}

// kontroluje nacitany token s ocakavanym a nasledne ho stravi
static bool match(Parser* parser, Token expected_token) {
    if (parser->current_token != expected_token) {
        return false;
    }

    consume(parser);
    return true;
}

// kontroluje nacitany token s ocakavanym a nasledne ho stravi a vypise chybu
static int expect(Parser *parser, Token expected_token) {
    if (parser->current_token != expected_token) {
        fprintf(stderr, "Expected token %d, found token %d\n", parser->current_token, expected_token);
        return 2;
    }

    consume(parser);
    return 0;
}


