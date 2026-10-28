//
// Created by mbabu on 10/17/26.
//

#include "parser.h"
#include "scanner.h"

static Token look_next(Parser* parser)
{
    return parser->current_token;
}
static Token move_previous(Parser* parser)
{
    return parser->previous_token;
}
static bool is_at_end(Parser* parser)
{    return look_next(parser)== T_EOF;
}
static Token move_next(Parser* parser){
    if ( !is_at_end(parser))
    {
        parser->previous_token= parser->current_token;

        parser->current_token = (Token)get_token(parser->scanner,&text);
    }
    return move_previous(parser);
}
String text;
/*1. expression
   2. equality == !=
   3. comparison <= < => >
   4.term + -
   5.factor * / 
   6. unary -
   7. primary bool
   */ 
static Expr* equality(Parser* parser){
    Expr* expr=comparison(parser);
    
    
    return; 
}

static Expr* expression(void){
    return equality;
}

int parser_init(Parser* parser, Scanner* scanner) {
    //parser->current_token = malloc(scanner->token_count*sizeof(Token));
    parser->scanner = scanner;
    //if (parser->current_token == NULL) {
      //  return 1;
    //}
    
    strInit(&text);
    parser->previous_token= T_ERROR;
    parser->current_token= (Token)get_token(parser->scanner,&text);    
    
    return 0;
}

/*void get_tokens(Parser* parser, Scanner* scanner) {
    Token current_token = get_token(scanner, &text);
    parser->tokens[0] = current_token;
    
    int i = 0;
    while (current_token != T_EOF) {
        Token current_token = get_token(scanner, &text);
        parser->tokens[i++] = current_token;
    }
}*/

