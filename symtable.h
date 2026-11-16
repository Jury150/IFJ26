#ifndef SYMTABLE_H
#define SYMTABLE_H

#include <stdbool.h>
#include <stddef.h>
#include "scanner.h"
#include "types.h"
#include "ast.h"

#define SYMTABLE_BUCKET_COUNT 101

//stav analyzy tela funkcie
//pouziva sa pri odvodeni navratoveho typu, ked sa funkcia vola pred definiciou
//FN_PENDING znamena, ze telo este nebolo analyzovane
//FN_IN_PROGRESS znamena, ze telo sa prave analyzuje a dalsie volanie je rekurzia
//FN_DONE znamena, ze telo je analyzovane a navratovy typ je znamy
typedef enum {
    FN_PENDING,
    FN_IN_PROGRESS,
    FN_DONE
} FunctionState;

//rozlisuje premennu a funkciu
typedef enum {
    SYMBOL_VARIABLE,
    SYMBOL_FUNCTION
} SymbolKind;

//uchovava typ a rozlisuje var od val
//parametre funkcii neskor ulozime ako nemodofikovatelne premenne
typedef struct {
    DataType type;
    bool is_mutable;
    unsigned id; //jedinecne cislo deklaracie -> generator rozlisi prekryte premenne
} VariableInfo;

//uchovava poradie typov parametrov a navratovy typ
//nazvy parametrov budu v lokalnom rozsahu funkcie
//explicitne uvedeny navratovy typ
//funckia s jednym argumentom lubovolneho typu
typedef struct {
    DataType *param_types;
    size_t param_count;
    DataType return_type;
    bool has_explicit_return_type;
    bool accepts_any_argument;
    Node *definition; //uzol definicie funkcie, pri vstavanych funkciach NULL
    FunctionState state;
} FunctionInfo;

//kind -> vieme ktoru cast pouzivat
//union -> polozka obsahuje bud udaje pre premennu
//alebo pre funkciu
typedef struct Symbol {
    char *name;
    SymbolKind kind;

    union {
        VariableInfo variable;
        FunctionInfo function;
    } data;

    struct Symbol *next;
} Symbol;

//pole zaciatkov tychto zoznamov
//101 -> zvolena pociatocna velkost tabulky
typedef struct {
    Symbol *buckets[SYMTABLE_BUCKET_COUNT];
} Symtable;

typedef enum {
    SYMTABLE_OK,
    SYMTABLE_EXISTS,
    SYMTABLE_ALLOC_ERROR,
    SYMTABLE_NO_SCOPE
} SymtableResult;

void symtable_init(Symtable *table);

Symbol *symtable_find(const Symtable *table, const char *name);

SymtableResult symtable_insert(Symtable *table, const char *name, SymbolKind kind);

void symtable_free(Symtable *table);


#endif