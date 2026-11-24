#include "scope.h"
#include <stdlib.h>

//inicializovanie scope
void scope_init(ScopeStack *stack) { stack->top = NULL; }

//otvori novy rozsah
//alokuje strukturu obsahujucu hash table
//inicializuje jej tabulku
//zapamata si doterajsi rozsah ako rodica
//nastavi novy rozsah ako aktualny
//pri uspechu -> true
//pri nedostatku pamate -> false
//pri zlyhani -> zasobnik nezmeneny
bool scope_push(ScopeStack *stack) {
    Scope *scope = malloc(sizeof *scope);

    if (scope == NULL) {
        return false;
    }

    symtable_init(&scope->symbols);
    scope->parent = stack->top;
    stack->top = scope;

    return true;
}

//overime ci zasobnik obsahuje rozsah
//ulozime si ukazovatel na aktualny rozsah
//nastavime jeho rodica ako novy aktualny rozsah
//uvolnime vsetky symboly v zatvaranom rozsahu
//uvolnime samotny rozsah
void scope_pop(ScopeStack *stack) {
    if (stack->top == NULL) {
        return;
    }

    Scope *scope = stack->top;
    stack->top = scope->parent;
    symtable_free(&scope->symbols);
    free(scope);
}

//postupne zatvori vsetky zostavajuce rozsahy
//pouzijeme pri ukonceni semantickej analyzy
//pouzijeme i ked analyza konci chybou
void scope_free(ScopeStack *stack) {
    while (stack->top != NULL) {
        scope_pop(stack);
    }
}

//hladam v aktualnom rozsahu
//ak meno nenajdem -> prejdem k rodicovi
//vraciam prvy najdeny symbol -> vnutorna premenna prekryje rovnomennu vonkajsiu
//pri pouziti premennej
Symbol *scope_find(const ScopeStack *stack, const char *name) {
    const Scope *scope = stack->top;

    while (scope != NULL) {
        Symbol *symbol = symtable_find(&scope->symbols, name);

        if (symbol != NULL) {
            return symbol;
        }

        scope = scope->parent;
    }

    return NULL;
}

//hlada iba v aktualnom rozsahu
//pri novej deklaracii
Symbol *scope_find_current(const ScopeStack *stack, const char *name) {
    if (stack->top == NULL) {
        return NULL;
    }

    return symtable_find(&stack->top->symbols, name);
}

//vkladam iba do tabulky na vrchole zasobnika
//rovnake meno v aktualnom rozsahu -> SYMTABLE_EXISTS
//rovnake meno v nadradenom rozsahu -> vlozeniu neprekaza
//pokial rozsah nie je otvoreny -> SYMTABLE_NO_SCOPE
SymtableResult scope_insert(ScopeStack *stack, const char *name, SymbolKind kind) {
    if (stack->top == NULL) {
        return SYMTABLE_NO_SCOPE;
    }

    return symtable_insert(&stack->top->symbols, name, kind);
}
