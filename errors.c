#include "errors.h"
#include "scanner.h"

void syntax_error(Parser* parser, char* expected) {
    ScannerTokenInfo* pos = &parser->scanner->token;
    fprintf(stderr, "Syntakticka chyba na riadku %zu, stlpec %zu: ocakavany %s ale najdeny %s\n",
            pos->line, pos->column, expected, token_to_text(parser->current_token));
}
