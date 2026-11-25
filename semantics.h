#ifndef SEMANTICS_H
#define SEMANTICS_H

#include "ast.h"
#include "scanner.h"
#include "scope.h"
#include "symtable.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

//spolocny stav jednej analyzy programu
//scopes -> vlastni zasobnik rozsahov a ich symboly
//main_function -> odkazuje na sybol funkcie oznacenej '@main'
//current_function -> ktoru funkciu kontrolujeme
//function_scope -> aky rozsah patri k jej telu
typedef struct {
    ScopeStack scopes;
    Symbol *main_function;
    Symbol *current_function;
    Scope *function_scope;
} SemanticContext;

typedef struct {
    DataType type;      //typ vysledku prikazu ak vykonavanie pokracuje
    bool falls_through; //true -> pokial moze pokracovat nasledujucim prikazom
    bool
        requires_explicit_unit; //pripad kedy prikaz moze byt na konci tela funkcie pri explicitnom navratovom type UNIT
} SemanticFlow;                 //pri uspesnom return je false -> pole 'type' vtedy nepouzijem

DataType semantic_type_from_token(Token token);

bool semantic_type_compatible(DataType expected, DataType actual);

int semantic_declare_variable(ScopeStack *stack, const char *name, DataType declared_type, DataType value_type,
                              bool is_mutable);

int semantic_check_assignment(const ScopeStack *stack, const char *name, DataType value_type);

int semantic_get_variable_type(const ScopeStack *stack, const char *name, DataType *type_out);

int semantic_declare_function(ScopeStack *stack, const char *name, DataType return_type);

int semantic_add_parameter(Symbol *function, DataType type);

int semantic_check_call(const ScopeStack *stack, const char *name, const DataType *arg_types, size_t arg_count);

int semantic_check_return(const Symbol *function, DataType value_type);

int semantic_check_main(const Symbol *function);

int semantic_logical_type(Token op, DataType left, DataType right, DataType *type_out);

int semantic_init(SemanticContext *context);

void semantic_free(SemanticContext *context);

int semantic_mark_main(SemanticContext *context, Symbol *function);

int semantic_finalize_main(const SemanticContext *context);

int semantic_unary_type(Token op, DataType operand, DataType *type_out);

int semantic_arithmetic_type(Token op, DataType left, DataType right, DataType *type_out);

int semantic_comparison_type(Token op, DataType left, DataType right, DataType *type_out);

int semantic_check_condition(DataType type);

int semantic_declare_parameter(ScopeStack *stack, const char *name, DataType type);

int semantic_register_builtins(ScopeStack *stack);

int semantic_enter_function(SemanticContext *context, Symbol *function);

int semantic_leave_function(SemanticContext *context);

int semantic_check_body_result(Symbol *function, DataType result_type);

int semantic_read_type(const Node *node, DataType *type_out);

int semantic_register_function_ast(SemanticContext *contex, const Node *node);

int semantic_register_program(SemanticContext *context, const Node *program);

int semantic_expression_type(const ScopeStack *stack, Node *node, DataType *type_out);

int semantic_declare_variable_ast(ScopeStack *stack, Node *node);

int semantic_infer_function(Symbol *function);

int semantic_call_type(const ScopeStack *stack, Node *node, DataType *type_out);

int semantic_value_type(const ScopeStack *stack, Node *node, DataType *type_out);

int semantic_check_assignment_ast(const ScopeStack *stack, Node *node);

int semantic_check_return_ast(const SemanticContext *context, Node *node);

int semantic_statement(SemanticContext *context, Node *node, SemanticFlow *flow_out);

int semantic_block(SemanticContext *context, Node *node, bool new_scope, SemanticFlow *flow_out);

int semantic_if(SemanticContext *context, Node *node, SemanticFlow *flow_out);

int semantic_while(SemanticContext *context, Node *node, SemanticFlow *flow_out);

int semantic_function_body(SemanticContext *context, Node *node);

int semantic_analyze(Node *program);

#endif
