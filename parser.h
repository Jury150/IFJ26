//
// Created by mbabu on 10/17/26.
//

#ifndef IFJ26_PARSER_H
#define IFJ26_PARSER_H

#include "scanner.h"

typedef struct {
    Scanner* scanner;
    int current;
    Token* tokens;
} Parser;

#endif //IFJ26_PARSER_H
