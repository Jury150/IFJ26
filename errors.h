#ifndef ERRORS_H
#define ERRORS_H

#include "parser.h"

int syntax_error(Parser* parser, char* expected);
int lexer_error(Scanner* scanner);

#endif
