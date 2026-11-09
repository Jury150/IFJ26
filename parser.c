/*-----------------------------------------------*
 | @brief Hlavny subor pre syntakticku analyzu
 | @date 17. 10. 2026
 | @authors Tym xplaskj00
 *-----------------------------------------------*/

#include "parser.h"
#include "expressions.h"
#include "errors.h"
#include "scanner.h"

/*-----------------------------------------------------------------------------------------------------------------------------------------------------*
 | PRAVIDLA GRAMATIKY
 | {} = volitelne
 | ✓ PROGRAM        :: PROLOG, {FUNDEF}, MAINFUN, {FUNDEF}
 | ✓ PROLOG         :: KW_IMPORT, "ifj26.*", T_EOL
 | ✓ MAINFUN        :: "@main", {EOL}, KW_DEF, T_IDENTIFICATOR, T_LEFT_BRACKET, T_RIGHT_BRACKET, T_COLON, TYPE, T_EQUAL, T_EOL, BLOCK
 | ✓ FUNDEF         :: KW_DEF, T_IDENTIFICATOR, T_LEFT_BRACKET, {PARAMS}, T_RIGHT_BRACKET, T_COLON, TYPE, T_EQUAL, ((T_EOL, BLOCK) | EXPR | FUNCALL)
 | ✓ BLOCK          :: STATEMENT, NEXT_STATEMENT, T_EOL
 | ✓ STATEMENT      :: VAR | VAL | FUNCALL | KW_RETURN | IF | WHILE | ASSIGN | EXPR
 | ✓ FUNCALL        :: T_IDENTIFICATOR, T_LEFT_BRACKET, ARGS, T_RIGHT_BRACKET
 | ✓ TYPE		    :: KW_STRING | KW_UNIT | KW_INT | KW_DOUBLE
 | ✓ PARAMS		    :: eps | (T_IDENTIFICATOR, T_COLON, TYPE), {NEXT_PARAMS}
 | ✓ ARGS		    :: eps | (T_IDENTIFICATOR, {NEXT_ARGS})
 | ✓ IF		        :: KW_IF, EXPR, KW_THEN, T_EOL, BLOCK, KW_ELSE, T_EOL, BLOCK
 | ✓ WHILE		    :: KW_WHILE, EXPR, KW_DO, T_EOL, BLOCK
 | ✓ ASSIGN		    :: T_IDENTIFICATOR, T_EQUAL, EXPR | FUNCALL
 | ✓ VAR		    :: KW_VAR, T_IDENTIFICATOR, {T_COLON, TYPE}, T_EQUAL, (EXPR | FUNCALL)
 | ✓ VAL		    :: KW_VAL, T_IDENTIFICATOR, {T_COLON, TYPE}, T_EQUAL, (EXPR | FUNCALL)
 | ✓ EXPR		    :: PSA
 *-----------------------------------------------------------------------------------------------------------------------------------------------------*/

/*---*
 |
 *---*/
Token consume(Parser *parser) {
    Token token = parser->current_token;
    parser->previous_token = token;

    if (token != T_EOF && token != T_ERROR && token != T_INTERNAL_ERROR) {
        parser->current_token = (Token)get_token(parser->scanner, &parser->token_attribute);

        if (parser->current_token == T_ERROR) {
            parser->error_code = 1;
            lexer_error(parser->scanner);
        }
    }

    return token;
}

/*---*
 |
 *---*/
bool check(const Parser *parser, Token token) {
    return parser->current_token == token;
}

/*---*
 |
 *---*/
bool match(Parser *parser, Token token) {
    if (!check(parser, token)) return false;

    consume(parser);

    return true;
}

/*---*
 |
 *---*/
int expect(Parser *parser, Token token) {
    if (!match(parser, token)) {
        return syntax_error(parser, token_to_text(token));
    }

    return 0;
}

int parse_block(Parser *parser);
int parse_statement(Parser *parser);
int parse_next_statement(Parser *parser);
int parse_if(Parser *parser);
int parse_while(Parser *parser);
int parse_var(Parser *parser);
int parse_val(Parser *parser);

int parser_init(Parser *parser, Scanner *scanner, String *attribute) {
    parser->scanner = scanner;
    parser->token_attribute = *attribute;
    parser->previous_token = T_ERROR;
    parser->error_code = 0;
    parser->current_token = (Token)get_token(scanner, attribute);

    if (parser->current_token == T_ERROR) {
        parser->error_code = 1;
        lexer_error(parser->scanner);
    }

    return parser->current_token == T_INTERNAL_ERROR ? 1 : 0;
}

int parse_type(Parser *parser) {
    switch (parser->current_token) {
        case KW_STRING: case KW_UNIT: case KW_INT: case KW_DOUBLE:
            consume(parser);
            return 0;

        default:
            return syntax_error(parser, "typ String, Unit, Int, alebo Double");
    }
}

int parse_prolog(Parser *parser) {
    if (expect(parser, KW_IMPORT) != 0) return 2;

    if (!check(parser, T_IDENTIFICATOR) || strcmp(parser->token_attribute.str, "ifj26") != 0) {
        return syntax_error(parser, "ifj26");
    }

    consume(parser);

    if (expect(parser, T_DOT) != 0 || expect(parser, T_MULTIPLY) != 0 ||
        expect(parser, T_EOL) != 0) return 2;

    return 0;
}

int parse_next_params(Parser *parser) {
    if (!match(parser, T_COMMA)) return 0;

    if (expect(parser, T_IDENTIFICATOR) != 0 || expect(parser, T_COLON) != 0 ||
        parse_type(parser) != 0) return 2;

    return parse_next_params(parser);
}

int parse_params(Parser *parser) {
    if (check(parser, T_RIGHT_BRACKET)) return 0;

    if (expect(parser, T_IDENTIFICATOR) != 0 || expect(parser, T_COLON) != 0 ||
        parse_type(parser) != 0) return 2;

    return parse_next_params(parser);
}

int parse_next_args(Parser *parser) {
    if (!match(parser, T_COMMA)) return 0;

    switch (parser->current_token) {
        case T_IDENTIFICATOR: case T_NUMBER: case T_ZERO: case T_DOUBLE: case T_STRING: case T_LONG_STRING:
            consume(parser);
            break;

        default:
            return syntax_error(parser, "literal alebo identifikator");
    }

    return parse_next_args(parser);
}

int parse_args(Parser *parser) {
    if (check(parser, T_RIGHT_BRACKET)) return 0;

    switch (parser->current_token) {
        case T_IDENTIFICATOR: case T_NUMBER: case T_ZERO: case T_DOUBLE: case T_STRING: case T_LONG_STRING:
            consume(parser);
            break;

        default:
            return syntax_error(parser, "literal alebo identifikator");
    }

    return parse_next_args(parser);
}

int parse_funcall_after_identifier(Parser *parser) {
    if (expect(parser, T_LEFT_BRACKET) != 0 || parse_args(parser) != 0 ||
        expect(parser, T_RIGHT_BRACKET) != 0) return 2;

    return 0;
}

int parse_funcall(Parser *parser) {
    if (expect(parser, T_IDENTIFICATOR) != 0) return 2;

    return parse_funcall_after_identifier(parser);
}

int parse_var(Parser *parser) {
    if (expect(parser, KW_VAR) != 0 || expect(parser, T_IDENTIFICATOR) != 0) return 2;

    if (match(parser, T_COLON) && parse_type(parser) != 0) return 2;

    if (expect(parser, T_EQUAL) != 0) return 2;

    return parse_expression(parser);
}

int parse_val(Parser *parser) {
    if (expect(parser, KW_VAL) != 0 || expect(parser, T_IDENTIFICATOR) != 0) return 2;

    if (match(parser, T_COLON) && parse_type(parser) != 0) return 2;

    if (expect(parser, T_EQUAL) != 0) return 2;

    return parse_expression(parser);
}

int parse_assign_after_identifier(Parser *parser) {
    if (expect(parser, T_EQUAL) != 0) return 2;

    return parse_expression(parser);
}

int parse_if(Parser *parser) {
    if (expect(parser, KW_IF) != 0 || parse_expression(parser) != 0 ||
        expect(parser, KW_THEN) != 0 || expect(parser, T_EOL) != 0 ||
        parse_block(parser) != 0 || expect(parser, KW_ELSE) != 0 ||
        expect(parser, T_EOL) != 0) return 2;

    return parse_block(parser);
}

int parse_while(Parser *parser) {
    if (expect(parser, KW_WHILE) != 0 || parse_expression(parser) != 0 ||
        expect(parser, KW_DO) != 0 || expect(parser, T_EOL) != 0) return 2;

    return parse_block(parser);
}

int parse_return(Parser *parser) {
    if (expect(parser, KW_RETURN) != 0) return 2;

    return check(parser, T_EOL) ? 0 : parse_expression(parser);
}

int parse_statement(Parser *parser) {
    switch (parser->current_token) {
        case KW_VAR: return parse_var(parser);
        case KW_VAL: return parse_val(parser);
        case KW_RETURN: return parse_return(parser);
        case KW_IF: return parse_if(parser);
        case KW_WHILE: return parse_while(parser);
        case T_IDENTIFICATOR:
            consume(parser);

            if (check(parser, T_EQUAL)) return parse_assign_after_identifier(parser);

            if (check(parser, T_LEFT_BRACKET)) return parse_funcall_after_identifier(parser);

            syntax_error(parser, "neocakavany token");
            return 2;

        default: return parse_expression(parser);
    }
}

int parse_next_statement(Parser *parser) {
    if (!match(parser, T_EOL)) return 0;

    while (match(parser, T_EOL)) {}

    if (check(parser, T_EOF) || check(parser, KW_ELSE)) return 0;

    if (parse_statement(parser) != 0) return 2;

    return parse_next_statement(parser);
}

int parse_block(Parser *parser) {
    if (check(parser, T_EOL) || check(parser, T_EOF) || check(parser, KW_ELSE)) return 2;

    if (parse_statement(parser) != 0) return 2;

    return parse_next_statement(parser);
}

int parse_fundef(Parser *parser) {
    if (expect(parser, KW_DEF) != 0 || expect(parser, T_IDENTIFICATOR) != 0 ||
        expect(parser, T_LEFT_BRACKET) != 0 || parse_params(parser) != 0 ||
        expect(parser, T_RIGHT_BRACKET) != 0 || expect(parser, T_COLON) != 0 ||
        parse_type(parser) != 0 || expect(parser, T_EQUAL) != 0) return 2;

    if (match(parser, T_EOL)) return parse_block(parser);

    if (check(parser, T_IDENTIFICATOR)) return parse_funcall(parser);

    return parse_expression(parser);
}

int parse_mainfun(Parser *parser) {
    if (!match(parser, T_MAIN_ANNOTATION) &&
        (expect(parser, T_SIGN) != 0 || expect(parser, KW_MAIN) != 0)) return 2;

    while (match(parser, T_EOL)) {}

    if (expect(parser, KW_DEF) != 0 || expect(parser, T_IDENTIFICATOR) != 0 ||
        expect(parser, T_LEFT_BRACKET) != 0 || expect(parser, T_RIGHT_BRACKET) != 0 ||
        expect(parser, T_COLON) != 0 || parse_type(parser) != 0 ||
        expect(parser, T_EQUAL) != 0 || expect(parser, T_EOL) != 0) return 2;

    return parse_block(parser);
}

/*---*
 |
 *---*/
int parse_program(Parser *parser) {
    int result = 0;

    if (parse_prolog(parser) != 0) {
        result = 2;
        goto done;
    }

    while (check(parser, KW_DEF)) {
        if (parse_fundef(parser) != 0) {
            result = 2;
            goto done;
        }

        while (match(parser, T_EOL)) {}
    }

    if (parse_mainfun(parser) != 0) {
        result = 2;
        goto done;
    }

    while (match(parser, T_EOL)) {}

    while (check(parser, KW_DEF)) {
        if (parse_fundef(parser) != 0) {
            result = 2;
            goto done;
        }
        while (match(parser, T_EOL)) {}
    }

    result = check(parser, T_EOF) ? 0 : 2;

done:
    return parser->error_code == 1 ? 1 : result;
}
