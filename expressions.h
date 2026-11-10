/*-----------------------------------------------*
 | @brief Hlavickovy subor pre analyzu vyrazov
 | @date 1. 11. 2026
 | @authors Tym xplaskj00
 *-----------------------------------------------*/

#ifndef EXPRESSIONS_H
#define EXPRESSIONS_H

#include "parser.h"

int parse_expression(Parser *parser, Node **out);
Node *operand_node(const Parser *parser);

#endif
