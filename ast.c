/*
 * Zakladny dynamicky AST v C.
 * Genericky uzol: typ + volitelna textova hodnota + dynamicke pole potomkov.
 */
#include "ast.h"

struct Node {
    int     type;      /* vlastne cislo typu uzla              */
    char   *value;     /* dynamicky retazec alebo NULL         */
    Node  **children;  /* dynamicke pole potomkov              */
    size_t  count;
    size_t  cap;
};

static void *check(void *p) {
    if (!p) {
        fprintf(stderr, "Nedostatok pamate\n");
        /*error message*/
    }
    return p;
}

Node *node_new(int type, const char *value) {
    Node *n = check(calloc(1, sizeof *n));
    n->type = type;
    if (value) {
        n->value = check(malloc(strlen(value) + 1));
        strcpy(n->value, value); 
    }
    return n;
}

/* Prida potomka na koniec, vrati rodica. */
Node *node_add(Node *parent, Node *child) {
    if (parent->count == parent->cap) {
        parent->cap = parent->cap ? parent->cap * 2 : 4;
        parent->children = check(realloc(parent->children,
                                         parent->cap * sizeof *parent->children));
    }
    parent->children[parent->count++] = child;
    return parent;
}

/* Rekurzivne uvolni uzol aj celu jeho podstrom. */
void node_free(Node *n) {
    if (!n) return;
    for (size_t i = 0; i < n->count; i++) node_free(n->children[i]);
    free(n->children);
    free(n->value);
    free(n);
}

/* Vypis stromu s odsadenim. 
void node_dump(const Node *n, int depth) {
    printf("%*s[%d]", depth * 2, "", n->type);
    if (n->value) printf(" %s", n->value);
    putchar('\n');
    for (size_t i = 0; i < n->count; i++) node_dump(n->children[i], depth + 1);
}
*/

/*
int main(void) {
    enum { ROOT, LEAF, ITEM };

    Node *root = node_new(ROOT, "root");
    Node *leaf = node_new(LEAF, "leaf");


    node_add(root, leaf);
    node_add(leaf, node_new(ITEM, "a"));
    node_add(leaf, node_new(ITEM, "b"));
    node_add(leaf, node_new(ITEM, "c"));
    node_add(root, node_new(ITEM, "d"));

    node_dump(root, 0);

    node_free(root);
    return 0;
}
*/