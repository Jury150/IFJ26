#include "symtable.h"
#include <stdlib.h>
#include <string.h>

//funkcia prevedie nazov na index do pola buckets
//hash * 31 -> zapojenie doterajsieho vysledku
//pripocitam ciselnu hodnotu aktualneho znaku
//"% SYMTABLE_BUCKET_COUNT" -> udrzi index medzi 0 - 100
//"name++" -> posunie ukazovatel na dalsi znak
static size_t symtable_hash(const char *name) {
    size_t hash = 0;

    while (*name != '\0') {
        hash = (hash * 31 + (unsigned char)*name) % SYMTABLE_BUCKET_COUNT;
        name++;
    }

    return hash;
}

//nastavenie vsetkych 101 ukazovatelov na NULL
//t.j. tabulka je prazdna
void symtable_init(Symtable *table) {
    for (size_t i = 0; i < SYMTABLE_BUCKET_COUNT; i++) {
        table->buckets[i] = NULL;
    }
}

//najprv vypocitam index a ziskam prvu polozku prislusneho zoznamu
//strcmp -> nazvy su rovnake
//nazov sedi -> vratime ukazovatel na najdeny symbol
//inak next
//ak dojdeme na koniec vratime NULL -> symbol neexistuje
Symbol *symtable_find(const Symtable *table, const char *name) {
    size_t index = symtable_hash(name);
    Symbol *current = table->buckets[index];

    while (current != NULL) {
        if (strcmp(current->name, name) == 0) {
            return current;
        }

        current = current->next;
    }

    return NULL;
}

//na zaciatku zistujem duplicitu -> existujucu polozku nemenim
//1. malloc vytvori polozku Symbol
//2. malloc vytvori priestor na nazov
//"strcpy" -> skopiruje nazov do pamate ktoru vlastni tabulka
//na konci vkladam polozku na zaciatku prislusneho zoznamu
SymtableResult symtable_insert(Symtable *table, const char *name, SymbolKind kind) {
    if (symtable_find(table, name) != NULL) {
        return SYMTABLE_EXISTS;
    }

    Symbol *item = malloc(sizeof *item);

    if (item == NULL) {
        return SYMTABLE_ALLOC_ERROR;
    }

    item->name = malloc(strlen(name) + 1);

    if (item->name == NULL) {
        free(item);
        return SYMTABLE_ALLOC_ERROR;
    }

    strcpy(item->name, name);
    size_t index = symtable_hash(name);
    item->next = table->buckets[index];
    item->kind = kind;
    if (kind == SYMBOL_VARIABLE) {
        item->data.variable.type = TYPE_UNKNOWN;
        item->data.variable.is_mutable = false;
    } else {
        item->data.function.param_types = NULL;
        item->data.function.param_count = 0;
        item->data.function.return_type = TYPE_UNKNOWN;
        item->data.function.has_explicit_return_type = false;
        item->data.function.accepts_any_argument = false;
        item->data.function.definition = NULL;
        item->data.function.state = FN_PENDING;
    }
    table->buckets[index] = item;

    return SYMTABLE_OK;
}

//prechadzam vsetky indexy a na kazdom uvolnim zoznam
//na konci nastavim zaciatok zoznamu na NULL
//t.j. tabulka zostane prazdna a mozem ju znova pouzivat
void symtable_free(Symtable *table) {
    for (size_t i = 0; i < SYMTABLE_BUCKET_COUNT; i++) {
        Symbol *current = table->buckets[i];

        while (current != NULL) {
            Symbol *next = current->next;
            if (current->kind == SYMBOL_FUNCTION) {
                free(current->data.function.param_types);
            }
            free(current->name);
            free(current);
            current = next;
        }

        table->buckets[i] = NULL;
    }
}
