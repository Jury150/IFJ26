#include "codegen.h"
#include "parser.h"
#include "semantics.h"

/* Zdrojovy program zo stdin: scanner -> parser -> semantika. */
int main(void) {
    String attribute;
    if (strInit(&attribute) != 0) {
        return 99;
    }

    Scanner scanner;
    scanner_init(&scanner, stdin);

    Parser parser;
    int result = parser_init(&parser, &scanner, &attribute);

    if (result == 0) {
        result = parse_program(&parser);
    }

    if (parser.current_token == T_INTERNAL_ERROR) {
        result = 99;
    }

    if (result == 0) {
        result = semantic_analyze(parser.ast);

        if (result != 0) {
            fprintf(stderr, "Semanticka analyza zlyhala (kod %d).\n", result);
        }
    }

#ifndef IFJ_SEMANTICS_TEST
    if (result == 0) {
        result = generate_code(parser.ast);
    }
#endif

    node_free(parser.ast);
    strFree(&parser.token_attribute);

    return result;
}
