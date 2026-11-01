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

int parser_init(Parser* parser, Scanner* scanner, String* attribute) {
    parser->scanner = scanner;
    parser->token_attribute = *attribute;
    parser->previous_token = T_ERROR;
    parser->current_token = (Token)get_token(scanner, attribute);
    
    return parser->current_token == T_INTERNAL_ERROR ? 1 : 0;
}

// odstrani token z prudu tokenov a vrati ho
static Token consume(Parser* parser) {
    Token consumed_token = parser->current_token;
    parser->previous_token = consumed_token;

    if (consumed_token != T_EOF && consumed_token != T_ERROR && consumed_token != T_INTERNAL_ERROR) {
        parser->current_token = get_token(parser->scanner, &parser->token_attribute);
    }

    return consumed_token;
}

// kontroluje nacitany token s ocakavanym
static bool check(const Parser* parser, Token expected_token) {
    return parser->current_token == expected_token;
}

// kontroluje nacitany token s ocakavanym a nasledne ho consumne a vrati true, ak sa tokeny zhoduju, inak vrati false
static bool match(Parser* parser, Token expected_token) {
    if (parser->current_token != expected_token) {
        return false;
    }

    consume(parser);
    return true;
}

// kontroluje nacitany token s ocakavanym a nasledne ho consumne a vypise chybu
static int expect(Parser* parser, Token expected_token) {
    if (!check(parser, expected_token)) {
        fprintf(stderr, "Expected token %d, found token %d\n", expected_token, parser->current_token);
        return 2;
    }

    consume(parser);
    return 0;
}

/**
 * Spracuje povinny prolog: import ifj26.*
 *
 * Po uspesnom navrate je aktualnym tokenom prvy token za prologom, pripadne T_EOF.
 *
 * @return 0 pri uspechu, 2 pri syntaktickej chybe.
 */
int parse_prolog(Parser* parser) {
    if (!match(parser, KW_IMPORT)) {
        return 2;
    }

    if (!check(parser, T_IDENTIFICATOR) ||
        strcmp(parser->token_attribute.str, "ifj26") != 0) {
        return 2;
    }
    consume(parser);

    if (expect(parser, T_DOT) != 0 ||
        expect(parser, T_MULTIPLY) != 0) {
        return 2;
    }

    if (!match(parser, T_EOL) && !check(parser, T_EOF)) {
        return 2;
    }

    return 0;
}


