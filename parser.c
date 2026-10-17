//
// Created by mbabu on 10/17/26.
//

#include "parser.h"
#include "scanner.h"

void parser_init(Parser* parser, Scanner* scanner) {
    parser->scanner = scanner;
    strInit(&parser->s);
    parser->current_token = get_token(scanner, &parser->s);
}

int parse_program(Parser* parser) {
    while (parser->current_token != T_EOF) {
        if (parser->current_token == T_ERROR || T_INTERNAL_ERROR) {
            return 1;
        }

        parser->current_token = get_token(parser->scanner, &parser->s);
    }

    return 0;
}
