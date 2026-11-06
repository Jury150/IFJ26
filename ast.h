#ifndef AST_H
#define AST_H

#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

typedef struct Node Node;

Node *node_new(int type, const char *value);
Node *node_add(Node *parent, Node *child);
void node_free(Node *n);

#endif