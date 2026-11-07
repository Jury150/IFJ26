#ifndef SEMANTICS_H
#define SEMANTICS_H

#include "ast.h"
#include "scanner.h"
#include "symtable.h"
#include "scope.h"

#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

//spolocny stav jednej analyzy programu
//scopes -> vlastni zasobnik rozsahov a ich symboly
//main_function -> odkazuje na sybol funkcie oznacenej '@main'
typedef struct {
    ScopeStack scopes;
    Symbol *main_function;
} SemanticContext;

DataType semantic_type_from_token(Token token);

bool semantic_type_compatible(DataType expected, DataType actual);

int semantic_declare_variable(ScopeStack *stack, const char *name, DataType declared_type, DataType value_type, bool is_mutable);

int semantic_check_assignment(const ScopeStack *stack, const char *name, DataType value_type);

int semantic_get_variable_type(const ScopeStack *stack, const char *name, DataType *type_out);

int semantic_declare_function(ScopeStack *stack, const char *name, DataType return_type);

int semantic_add_parameter(Symbol *function, DataType type);

int semantic_check_call(const ScopeStack *stack, const char *name, const DataType *arg_types, size_t arg_count);

int semantic_check_return(const Symbol *function, DataType value_type);

int semantic_check_main(const Symbol *function);

int semantic_init(SemanticContext *context);

void semantic_free(SemanticContext *context);

int semantic_mark_main(SemanticContext *context, Symbol *function);

int semantic_finalize_main(const SemanticContext *context);

#endif