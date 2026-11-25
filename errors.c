#include "errors.h"
#include "scanner.h"

int lexer_error(Scanner *scanner) {
    ScannerTokenInfo *pos = &scanner->token;
    char *msg;

    switch (scanner->error_type) {
    case E_LEADING_TAB:
        msg = "Tabulator na zaciatku riadku";
        break;
    case E_INVALID_CHARACTER:
        msg = "Neplatny znak";
        break;
    case E_INVALID_INTERPOLATION:
        msg = "Neplatny interpolovany retazec";
        break;
    default:
        msg = "Neznama chyba lexera";
        break;
    }

    fprintf(stderr, "Lexikalna chyba na riadku %zu, stlpec %zu: %s\n", pos->line, pos->column, msg);
    return 1;
}

int syntax_error(Parser *parser, char *expected) {
    if (parser->current_token == T_ERROR)
        return 0;
    ScannerTokenInfo *pos = &parser->scanner->token;
    fprintf(stderr, "Syntakticka chyba na riadku %zu, stlpec %zu: ocakavany %s ale najdeny %s\n", pos->line,
            pos->column, expected, token_to_text(parser->current_token));
    return 2;
}
