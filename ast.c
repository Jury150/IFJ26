/*
 * Zakladny dynamicky AST v C.
 * Genericky uzol: typ + volitelna textova hodnota + dynamicke pole potomkov.
 */
#include "ast.h"

/* Pri nedostatku pamate konci s internou chybou 99. */
static void *ast_check_alloc(void *p) {
    if (!p) {
        fprintf(stderr, "Nedostatok pamate\n");
        exit(99);
    }
    return p;
}

Node *node_new(int type, const char *value) {
    Node *n = ast_check_alloc(calloc(1, sizeof *n));
    n->type = type;
    n->data_type = TYPE_UNKNOWN;
    if (value) {
        n->value = ast_check_alloc(malloc(strlen(value) + 1));
        strcpy(n->value, value);
    }
    return n;
}

/* Prida potomka na koniec, vrati rodica. */
Node *node_add(Node *parent, Node *child) {
    if (parent->count == parent->cap) {
        parent->cap = parent->cap ? parent->cap * 2 : 4;
        parent->children = ast_check_alloc(realloc(parent->children, parent->cap * sizeof *parent->children));
    }
    parent->children[parent->count++] = child;
    return parent;
}

/* Rekurzivne uvolni uzol aj celu jeho podstrom. */
void node_free(Node *n) {
    if (!n)
        return;
    for (size_t i = 0; i < n->count; i++)
        node_free(n->children[i]);
    free(n->children);
    free(n->value);
    free(n);
}

const char *node_type_name(int type) {
    static const char *names[] = {"PROGRAM", "FUNDEF",  "MAIN",        "PARAMS",     "PARAM",    "TYPE",
                                  "BLOCK",   "VAR",     "VAL",         "ASSIGN",     "IF",       "WHILE",
                                  "RETURN",  "FUNCALL", "ARGS",        "IDENTIFIER", "INT",      "DOUBLE",
                                  "STRING",  "BINOP",   "UNARY_MINUS", "UNIT",       "INT2FLOAT",
                                  "BOOL",    "NOT"};
    if (type < 0 || (size_t)type >= sizeof names / sizeof names[0])
        return "?";
    return names[type];
}

/* Vypis stromu s odsadenim (na ladenie). */
void node_dump(const Node *n, int depth) {
    if (!n)
        return;
    printf("%*s%s", depth * 2, "", node_type_name(n->type));
    if (n->value)
        printf(" \"%s\"", n->value);
    putchar('\n');
    for (size_t i = 0; i < n->count; i++)
        node_dump(n->children[i], depth + 1);
}
