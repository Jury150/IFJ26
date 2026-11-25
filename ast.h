#ifndef AST_H
#define AST_H

#include "types.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Typy uzlov AST */
typedef enum {
    NODE_PROGRAM,     /* [FUNDEF | MAIN ...]                          */
    NODE_FUNDEF,      /* value = meno, [PARAMS, TYPE, telo]           */
    NODE_MAIN,        /* value = meno, [TYPE, BLOCK]                  */
    NODE_PARAMS,      /* value = tvar zoznamov ("1,1"), [PARAM ...]   */
    NODE_PARAM,       /* value = meno, [TYPE]                         */
    NODE_TYPE,        /* value = "Int" | "Double" | "String" | "Unit" | NULL (neuvedeny) */
    NODE_BLOCK,       /* [prikazy ...]                                */
    NODE_VAR,         /* value = meno, [TYPE, vyraz]                  */
    NODE_VAL,         /* value = meno, [TYPE, vyraz]                  */
    NODE_ASSIGN,      /* value = meno, [vyraz]                        */
    NODE_IF,          /* [podmienka, BLOCK, BLOCK]                    */
    NODE_WHILE,       /* [podmienka, BLOCK]                           */
    NODE_RETURN,      /* [vyraz] alebo bez potomkov                   */
    NODE_FUNCALL,     /* value = meno, [ARGS]                         */
    NODE_ARGS,        /* value = tvar zoznamov / NULL, [vyraz ...]    */
    NODE_IDENTIFIER,  /* value = meno                                 */
    NODE_INT,         /* value = lexema                               */
    NODE_DOUBLE,      /* value = lexema                               */
    NODE_STRING,      /* value = obsah retazca                        */
    NODE_BINOP,       /* value = operator, [lavy, pravy]              */
    NODE_UNARY_MINUS, /* [vyraz]                                      */
    NODE_UNIT,        /* literal ()                                   */
    NODE_INT2FLOAT,   /* [vyraz] implicitna konverzia Int -> Double, vklada semantika */
    NODE_BOOL,        /* value = "true" | "false" (BOOLTHEN)          */
    NODE_NOT          /* [vyraz] unarna negacia ! (BOOLTHEN)          */
} NodeType;

typedef struct Node Node;

struct Node {
    int type;           /* hodnota z NodeType                   */
    DataType data_type; /* typ doplneny semantikou, inak TYPE_UNKNOWN */
    unsigned var_id;    /* jedinecne cislo premennej (shadowing), 0 = nie je premenna */
    char *value;        /* dynamicky retazec alebo NULL         */
    Node **children;    /* dynamicke pole potomkov              */
    size_t count;
    size_t cap;
};

Node *node_new(int type, const char *value);
Node *node_add(Node *parent, Node *child);
void node_free(Node *n);
const char *node_type_name(int type);
void node_dump(const Node *n, int depth);

#endif
