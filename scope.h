#ifndef SCOPE_H
#define SCOPE_H

#include "symtable.h"

//symbols -> tabulka nazvov deklarovanych v danom rozsahu
//parent -> ukazuje na nadradeny rozsah
typedef struct Scope {
    Symtable symbols;
    struct Scope *parent;
} Scope;

//top -> ukazuje na aktualny najvnutornejsi rozsah
typedef struct {
    Scope *top;
} ScopeStack;

void scope_init(ScopeStack *stack);

bool scope_push(ScopeStack *stack);

void scope_pop(ScopeStack *stack);

void scope_free(ScopeStack *stack);

Symbol *scope_find(const ScopeStack *stack, const char *name);
Symbol *scope_find_current(const ScopeStack *stack, const char *name);

SymtableResult scope_insert(ScopeStack *stack, const char *name, SymbolKind kind);


#endif