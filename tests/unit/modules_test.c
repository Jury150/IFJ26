#include "semantics.h"
#include "str_manage.h"

#include <assert.h>
#include <stdio.h>

static void test_types(void) {
    DataType out = TYPE_UNKNOWN;

    assert(semantic_type_from_token(KW_INT) == TYPE_INT);
    assert(semantic_type_from_token(T_ZERO) == TYPE_INT);
    assert(semantic_type_from_token(T_DOUBLE) == TYPE_DOUBLE);
    assert(semantic_type_from_token(T_LONG_STRING) == TYPE_STRING);
    assert(semantic_type_compatible(TYPE_DOUBLE, TYPE_INT));
    assert(!semantic_type_compatible(TYPE_INT, TYPE_DOUBLE));
    assert(!semantic_type_compatible(TYPE_UNKNOWN, TYPE_INT));
    assert(!semantic_type_compatible(TYPE_BOOL, TYPE_BOOL));

    assert(semantic_arithmetic_type(T_PLUS, TYPE_INT, TYPE_DOUBLE, &out) == 0);
    assert(out == TYPE_DOUBLE);
    assert(semantic_arithmetic_type(T_PLUS, TYPE_STRING, TYPE_STRING, &out) == 0);
    assert(out == TYPE_STRING);
    assert(semantic_arithmetic_type(T_MINUS, TYPE_STRING, TYPE_STRING, &out) == 6);
    assert(semantic_arithmetic_type(T_EQUAL, TYPE_INT, TYPE_INT, &out) == 99);
    assert(semantic_arithmetic_type(T_PLUS, TYPE_INT, TYPE_INT, NULL) == 99);

    assert(semantic_comparison_type(T_LEFT_BEAK, TYPE_STRING, TYPE_STRING, &out) == 0);
    assert(out == TYPE_BOOL);
    assert(semantic_comparison_type(T_DOUBLE_EQUAL, TYPE_INT, TYPE_DOUBLE, &out) == 0);
    assert(semantic_comparison_type(T_LEFT_BEAK, TYPE_UNIT, TYPE_UNIT, &out) == 6);
    assert(semantic_comparison_type(T_PLUS, TYPE_INT, TYPE_INT, &out) == 99);

    assert(semantic_unary_type(T_MINUS, TYPE_DOUBLE, &out) == 0 && out == TYPE_DOUBLE);
    assert(semantic_unary_type(T_PLUS, TYPE_STRING, &out) == 6);
    assert(semantic_unary_type(T_MULTIPLY, TYPE_INT, &out) == 99);
    assert(semantic_check_condition(TYPE_BOOL) == 0);
    assert(semantic_check_condition(TYPE_INT) == 6);
}

static void test_dynamic_string(void) {
    String text;
    assert(strInit(&text) == 0);
    assert(text.length == 0 && strCompare(&text, "") == 0);
    assert(strAddChar(&text, 'A') == 0);
    assert(strAddChar(&text, '\0') == 0);
    assert(strAddChar(&text, 'B') == 0);
    assert(text.length == 3);
    assert(text.str[0] == 'A' && text.str[1] == '\0' && text.str[2] == 'B');
    strClear(&text);
    assert(text.length == 0 && text.str[0] == '\0');
    assert(strAddChar(&text, 'z') == 0 && strCompare(&text, "z") == 0);
    strFree(&text);
    assert(text.str == NULL && text.length == 0);
}

static void test_scope_and_variables(void) {
    ScopeStack scopes;
    DataType type = TYPE_UNKNOWN;
    scope_init(&scopes);
    assert(scope_find(&scopes, "x") == NULL);
    assert(scope_insert(&scopes, "x", SYMBOL_VARIABLE) == SYMTABLE_NO_SCOPE);
    assert(scope_push(&scopes));

    assert(semantic_declare_variable(&scopes, "x", TYPE_INT, TYPE_INT, true) == 0);
    assert(semantic_declare_variable(&scopes, "fixed", TYPE_UNKNOWN, TYPE_STRING, false) == 0);
    assert(semantic_declare_variable(&scopes, "x", TYPE_INT, TYPE_INT, true) == 4);
    assert(semantic_declare_variable(&scopes, "bad", TYPE_INT, TYPE_STRING, true) == 6);
    assert(semantic_get_variable_type(&scopes, "x", &type) == 0 && type == TYPE_INT);
    assert(semantic_get_variable_type(&scopes, "missing", &type) == 3 && type == TYPE_UNKNOWN);
    assert(semantic_check_assignment(&scopes, "x", TYPE_DOUBLE) == 6);
    assert(semantic_check_assignment(&scopes, "x", TYPE_STRING) == 6);
    assert(semantic_declare_variable(&scopes, "wide", TYPE_DOUBLE, TYPE_INT, true) == 0);
    assert(semantic_check_assignment(&scopes, "wide", TYPE_INT) == 0);
    assert(semantic_check_assignment(&scopes, "fixed", TYPE_STRING) == 7);
    assert(semantic_check_assignment(&scopes, "missing", TYPE_INT) == 3);

    Symbol *outer_x = scope_find(&scopes, "x");
    assert(scope_push(&scopes));
    assert(scope_find(&scopes, "x") == outer_x);
    assert(semantic_declare_variable(&scopes, "x", TYPE_STRING, TYPE_STRING, false) == 0);
    assert(scope_find(&scopes, "x") != outer_x);
    assert(semantic_get_variable_type(&scopes, "x", &type) == 0 && type == TYPE_STRING);
    assert(semantic_declare_variable(&scopes, "x", TYPE_STRING, TYPE_STRING, false) == 4);
    scope_pop(&scopes);
    assert(scope_find(&scopes, "x") == outer_x);
    scope_free(&scopes);
    assert(scopes.top == NULL);
}

static size_t test_hash(const char *name) {
    size_t hash = 0;
    while (*name != '\0') hash = (hash * 31 + (unsigned char)*name++) % SYMTABLE_BUCKET_COUNT;
    return hash;
}

static void test_symbol_table_collisions(void) {
    Symtable table;
    char first[32] = "collision_0";
    char second[32] = "";
    symtable_init(&table);

    for (unsigned i = 1; i < 10000; i++) {
        (void)snprintf(second, sizeof second, "collision_%u", i);
        if (test_hash(first) == test_hash(second)) break;
    }
    assert(test_hash(first) == test_hash(second));
    assert(symtable_insert(&table, first, SYMBOL_VARIABLE) == SYMTABLE_OK);
    assert(symtable_insert(&table, second, SYMBOL_FUNCTION) == SYMTABLE_OK);
    assert(symtable_insert(&table, first, SYMBOL_FUNCTION) == SYMTABLE_EXISTS);
    assert(symtable_find(&table, first)->kind == SYMBOL_VARIABLE);
    assert(symtable_find(&table, second)->kind == SYMBOL_FUNCTION);
    symtable_free(&table);
    assert(symtable_find(&table, first) == NULL);
}

static void test_functions_and_builtins(void) {
    ScopeStack scopes;
    DataType args[] = {TYPE_INT, TYPE_STRING};
    scope_init(&scopes);
    assert(semantic_declare_function(&scopes, "f", TYPE_INT) == 99);
    assert(scope_push(&scopes));

    assert(semantic_declare_function(&scopes, "f", TYPE_INT) == 0);
    Symbol *function = scope_find_current(&scopes, "f");
    assert(function != NULL && function->kind == SYMBOL_FUNCTION);
    assert(semantic_add_parameter(function, TYPE_INT) == 0);
    assert(semantic_add_parameter(function, TYPE_STRING) == 0);
    assert(semantic_add_parameter(function, TYPE_UNKNOWN) == 6);
    assert(semantic_check_call(&scopes, "f", args, 2) == 0);
    assert(semantic_check_call(&scopes, "f", args, 1) == 5);
    assert(semantic_check_call(&scopes, "f", NULL, 1) == 99);
    assert(semantic_check_call(&scopes, "absent", NULL, 0) == 3);
    assert(semantic_check_return(function, TYPE_INT) == 0);
    assert(semantic_check_return(function, TYPE_STRING) == 6);
    assert(semantic_check_return(NULL, TYPE_UNIT) == 10);
    assert(semantic_declare_function(&scopes, "f", TYPE_INT) == 4);

    assert(semantic_register_builtins(&scopes) == 0);
    DataType print_arg[] = {TYPE_UNIT};
    assert(semantic_check_call(&scopes, "print", print_arg, 1) == 0);
    assert(semantic_check_call(&scopes, "print", NULL, 0) == 5);
    assert(semantic_check_call(&scopes, "strLength", args, 1) == 5);

    assert(semantic_declare_function(&scopes, "main", TYPE_UNIT) == 0);
    Symbol *main_function = scope_find_current(&scopes, "main");
    assert(semantic_check_main(main_function) == 0);
    assert(semantic_check_main(NULL) == 3);
    assert(semantic_add_parameter(main_function, TYPE_INT) == 0);
    assert(semantic_check_main(main_function) == 5);
    scope_free(&scopes);
}

int main(void) {
    test_types();
    test_dynamic_string();
    test_scope_and_variables();
    test_symbol_table_collisions();
    test_functions_and_builtins();
    puts("Module unit tests: passed");
    return 0;
}
