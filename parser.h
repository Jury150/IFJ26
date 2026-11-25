/*---------------------------------------------------*
 | @brief Hlavickovy subor pre syntakticku analyzu
 | @date 17. 10. 2026
 | @authors Tym xplaskj00
 *---------------------------------------------------*/

#ifndef IFJ26_PARSER_H
#define IFJ26_PARSER_H

#include "ast.h"
#include "scanner.h"

typedef struct {
    Scanner *scanner;
    Token current_token;
    Token previous_token;
    String token_attribute;
    int error_code;
    bool allow_unit_expression;
    Node *ast;
} Parser;

typedef char *Expr;
Token consume(Parser *parser);
bool check(const Parser *parser, Token token);
int parser_init(Parser *parser, Scanner *scanner, String *attribute);
int parse_program(Parser *parser);
int parse_prolog(Parser *parser);
int parse_type(Parser *parser, Node **out);
int parse_params(Parser *parser, Node **out);
int parse_param_lists(Parser *parser, Node **out);
int parse_args(Parser *parser, Node **out);
int parse_funcall(Parser *parser, Node **out);
int parse_funcall_after_identifier(Parser *parser, Node *call, Node **out);

#endif //IFJ26_PARSER_H
