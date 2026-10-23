//
// Created by mbabu on 10/17/26.
//

#include "parser.h"
#include "scanner.h"

String text;

int parser_init(Parser* parser, Scanner* scanner) {
    parser->tokens = malloc(scanner->token_count*sizeof(Token));

    if (parser->tokens == NULL) {
        return 1;
    }

    strInit(&text);
    return 0;
}

void get_tokens(Parser* parser, Scanner* scanner) {
    Token current_token = get_token(scanner, &text);
    parser->tokens[0] = current_token;

    while (current_token != T_EOF) {
        int i = 0;
        Token current_token = get_token(scanner, &text);
        parser->tokens[i++] = current_token;
    }
}
