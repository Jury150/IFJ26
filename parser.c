//
// Created by mbabu on 10/17/26.
//

#include "parser.h"
#include "scanner.h"

Parser* parser_init(Token* tokens, int token_count) {
    Parser* parser = (Parser*) malloc(sizeof(Parser));
    if (parser == NULL) {
        return NULL;
    }

    parser->tokens = tokens;
    parser->token_count = token_count;
    parser->current = 0;

    return parser;
}

void parser_free(Parser* parser) {
    free(parser);
}
