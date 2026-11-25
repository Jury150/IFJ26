#include "semantics.h"
#include <stdint.h>

//pocitadlo pre jedinecne cisla premennych (var_id)
//kazda deklaracia (var, val, parameter) dostane nove cislo od 1
//nuluje sa v 'semantic_init'
static unsigned semantic_next_var_id = 0;

//kontext prave prebiehajucej analyzy
//vdaka nemu moze volanie funkcie spustit analyzu tela volanej funkcie
//nastavuje sa v 'semantic_analyze'
static SemanticContext *semantic_active_context = NULL;

//prevedenie tokenu z lexikalnej na semanticky typ
DataType semantic_type_from_token(Token token) {
    switch (token) {
    case KW_INT:
    case T_NUMBER:
    case T_ZERO:
        return TYPE_INT;

    case KW_DOUBLE:
    case T_DOUBLE:
        return TYPE_DOUBLE;

    case KW_STRING:
    case T_STRING:
    case T_LONG_STRING:
        return TYPE_STRING;

    case KW_UNIT:
        return TYPE_UNIT;

    case KW_BOOLEAN:
    case KW_TRUE:
    case KW_FALSE:
        return TYPE_BOOL;

    default:
        return TYPE_UNKNOWN;
    }
}

//expected -> typ ktory ocakavame
//actual -> typ ktory mame
bool semantic_type_compatible(DataType expected, DataType actual) {
    //BOOLTHEN -> Boolean je plnohodnotny typ (Bool je kompatibilny iba s Bool)
    if (expected == TYPE_UNKNOWN || actual == TYPE_UNKNOWN) {
        return false;
    }

    if (expected == actual) {
        return true;
    }

    return expected == TYPE_DOUBLE && actual == TYPE_INT;
}

//overi ze mame otvoreny rozsah
//odmietne rovnake meno v aktualnom rozsahu
//deklarovany typ chyba -> prevezme typ pravej strany
//kontrola kompatibility
//po uspesnych kontrolach vlozi premennu
//prideli jej jedinecne cislo 'id' (pre generator -> rozlisenie prekrytych premennych)
//0 -> uspech
//4 -> nepovolena redefinicia
//6 -> nekompatibilny / neodvoditelny typ
//99 -> interna chyba (zlyhanie alokacie)
int semantic_declare_variable(ScopeStack *stack, const char *name, DataType declared_type, DataType value_type,
                              bool is_mutable) {
    if (stack->top == NULL) {
        return 99;
    }

    if (scope_find_current(stack, name) != NULL) {
        return 4;
    }

    DataType type = declared_type;

    if (type == TYPE_UNKNOWN) {
        type = value_type;
    }

    if (!semantic_type_compatible(type, value_type)) {
        return 6;
    }

    SymtableResult result = scope_insert(stack, name, SYMBOL_VARIABLE);

    if (result == SYMTABLE_EXISTS) {
        return 4;
    }

    if (result != SYMTABLE_OK) {
        return 99;
    }

    Symbol *symbol = scope_find_current(stack, name);
    symbol->data.variable.type = type;
    symbol->data.variable.is_mutable = is_mutable;
    symbol->data.variable.id = ++semantic_next_var_id;

    return 0;
}

//kontrola priradenia do existujucej premennej
//0 -> priradenie povolene
//3 -> meno neexistuje
//6 -> meno oznacuje funkciu alebo typ hodnoty nesedi
//7 -> pokus o zapis do 'val' alebo parametra
//99 -> chyba otvoreny rozsah
int semantic_check_assignment(const ScopeStack *stack, const char *name, DataType value_type) {
    if (stack->top == NULL) {
        return 99;
    }

    Symbol *symbol = scope_find(stack, name);

    if (symbol == NULL) {
        return 3;
    }

    if (symbol->kind != SYMBOL_VARIABLE) {
        return 6;
    }

    if (!symbol->data.variable.is_mutable) {
        return 7;
    }

    if (!semantic_type_compatible(symbol->data.variable.type, value_type)) {
        return 6;
    }

    return 0;
}

//zistenie typu pouzitej premennej
//return -> vracia uspech / chybovy kod
//type_out -> zapise najdeny typ
int semantic_get_variable_type(const ScopeStack *stack, const char *name, DataType *type_out) {
    *type_out = TYPE_UNKNOWN;

    if (stack->top == NULL) {
        return 99;
    }

    Symbol *symbol = scope_find(stack, name);

    if (symbol == NULL) {
        return 3;
    }

    if (symbol->kind != SYMBOL_VARIABLE) {
        return 6;
    }

    if (symbol->data.variable.type == TYPE_UNKNOWN) {
        return 6;
    }

    *type_out = symbol->data.variable.type;

    return 0;
}

//kontrola deklarovania funkcii
//0 -> funkcia uspesne ulozena
//4 -> v aktualnom rozsahu uz existuje symbol s rovnakym nazvom
//99 -> interna chyba
int semantic_declare_function(ScopeStack *stack, const char *name, DataType return_type) {
    if (stack->top == NULL) {
        return 99;
    }

    SymtableResult result = scope_insert(stack, name, SYMBOL_FUNCTION);

    if (result == SYMTABLE_EXISTS) {
        return 4;
    }

    if (result != SYMTABLE_OK) {
        return 99;
    }

    Symbol *symbol = scope_find_current(stack, name);
    symbol->data.function.return_type = return_type;
    symbol->data.function.has_explicit_return_type = return_type != TYPE_UNKNOWN;

    return 0;
}

//overime ze sme dostali symbol funkcie / inak 99
//info -> ukazuje priamo na udaje funkcie ulozenej v symbole
//3. if kontrola -> zabrani preteceniu pri vypocte velkosti alokacie
//realloc -> zvacsi pole o jeden typ
//novy typ zapiseme na koniec a aktualizujeme pocet parametrov
//0 -> typ parametra sa uspesne pridal do signatury funkcie
//6 -> TYPE_UNKNOWN, t.j. nemame platny urceny typ
//99 -> interna chyba
int semantic_add_parameter(Symbol *function, DataType type) {
    if (function == NULL || function->kind != SYMBOL_FUNCTION) {
        return 99;
    }

    if (function->data.function.accepts_any_argument) {
        return 99;
    }

    if (type == TYPE_UNKNOWN) {
        return 6;
    }

    FunctionInfo *info = &function->data.function;

    if (info->param_count >= SIZE_MAX / sizeof *info->param_types) {
        return 99;
    }

    size_t new_count = info->param_count + 1;

    DataType *new_types = realloc(info->param_types, new_count * sizeof *new_types);

    if (new_types == NULL) {
        return 99;
    }

    new_types[info->param_count] = type;
    info->param_types = new_types;
    info->param_count = new_count;

    return 0;
}

//kontrola volania funkcie
//ci existuje a ci dostala spravny pocet
//a typy argumentov
//0 -> funckia existuje a argumenty vyhovuju
//3 -> meno neexistuje
//5 -> nespravny pocet alebo typ argumentov
//6 -> najdene meno oznacuje premennu ktoru sa pokusame volat
//99 -> interna chyba
int semantic_check_call(const ScopeStack *stack, const char *name, const DataType *arg_types, size_t arg_count) {
    if (stack->top == NULL) {
        return 99;
    }

    if (arg_count > 0 && arg_types == NULL) {
        return 99;
    }

    Symbol *symbol = scope_find(stack, name);

    if (symbol == NULL) {
        return 3;
    }

    if (symbol->kind != SYMBOL_FUNCTION) {
        return 6;
    }

    const FunctionInfo *info = &symbol->data.function;

    if (arg_count != info->param_count) {
        return 5;
    }

    if (info->accepts_any_argument) {
        if (info->param_count != 1) {
            return 99;
        }

        DataType type = arg_types[0];

        if (type != TYPE_INT && type != TYPE_DOUBLE && type != TYPE_STRING && type != TYPE_UNIT &&
            type != TYPE_BOOL) {
            return 5;
        }

        return 0;
    }

    for (size_t i = 0; i < arg_count; i++) {
        if (!semantic_type_compatible(info->param_types[i], arg_types[i])) {
            return 5;
        }
    }

    return 0;
}

//kontrola explicitneho return-u
//function -> ukazuje na funkciu ktorej telo prave kontrolujeme
//NULL -> mimo funkcie -> return nie je povoleny
//0 -> navrat je povoleny
//6 -> chyba explicitny navratovy typ / typ navratovej hodnoty nevyhovuje
//10 -> return sa nachadza mimo funkcie
//99 -> interna chyba
int semantic_check_return(const Symbol *function, DataType value_type) {
    if (function == NULL) {
        return 10;
    }

    if (function->kind != SYMBOL_FUNCTION) {
        return 99;
    }

    const FunctionInfo *info = &function->data.function;

    if (!info->has_explicit_return_type) {
        return 6;
    }

    if (value_type == TYPE_UNKNOWN) {
        return 6;
    }

    if (info->return_type == TYPE_UNIT) {
        return 0;
    }

    return semantic_type_compatible(info->return_type, value_type) ? 0 : 6;
}

//kontrola signatury '@main'
//0 -> platna signatura
//3 -> vstupna funkcia chyba
//5 -> vstupna funkcia ma parametre
//6 -> vysledny navratovy typ nie je 'Unit'
//99 -> interna chyba
int semantic_check_main(const Symbol *function) {
    if (function == NULL) {
        return 3;
    }

    if (function->kind != SYMBOL_FUNCTION) {
        return 99;
    }

    if (function->data.function.param_count != 0) {
        return 5;
    }

    if (function->data.function.return_type != TYPE_UNIT) {
        return 6;
    }

    return 0;
}

//vytvori globalny rozsah do ktoreho budeme registrovat funkcie
//vynuluje pocitadlo cisel premennych
//99 -> pri nedostatku pamate
int semantic_init(SemanticContext *context) {
    semantic_next_var_id = 0;
    scope_init(&context->scopes);
    context->main_function = NULL;
    context->current_function = NULL;
    context->function_scope = NULL;

    if (!scope_push(&context->scopes)) {
        return 99;
    }

    int result = semantic_register_builtins(&context->scopes);

    if (result != 0) {
        semantic_free(context);
        return result;
    }

    return 0;
}

//uvolnenie rozsahu
void semantic_free(SemanticContext *context) {
    context->main_function = NULL;
    context->current_function = NULL;
    context->function_scope = NULL;
    scope_free(&context->scopes);
}

//volam pri anotacii '@main'
//prvu oznacenu funkciu si zapamata
//4 -> pri dalsej anotacii
//povodny ukazatel pri chybe nemeni
int semantic_mark_main(SemanticContext *context, Symbol *function) {
    if (function == NULL || function->kind != SYMBOL_FUNCTION) {
        return 99;
    }

    if (context->main_function != NULL) {
        return 4;
    }

    context->main_function = function;

    return 0;
}

//zavolame na konci ked uz pozname navratove typy
//vyuzije kontrolu 'semantic_check_main'
int semantic_finalize_main(const SemanticContext *context) { return semantic_check_main(context->main_function); }

//pomocna funkcia
//zistuje ci je typ ciselny
//true -> pre INT / DOUBLE
static bool semantic_is_numeric(DataType type) { return type == TYPE_INT || type == TYPE_DOUBLE; }

//kontrola porovnavacich operatorov
//'<, <=, >, >= -> prijimaju dve cisla alebo retazce
//'==, !=' -> prijimaju hodnoty rovnakeho typu / cisla
//0 -> uspech
//6 -> nepovolene typy
//99 -> interna chyba / nespravny operator / chybajuca vystupna adresa
int semantic_comparison_type(Token op, DataType left, DataType right, DataType *type_out) {
    if (type_out == NULL) {
        return 99;
    }

    *type_out = TYPE_UNKNOWN;

    bool equality = op == T_DOUBLE_EQUAL || op == T_NOT_EQUAL;
    bool ordering = op == T_LEFT_BEAK || op == T_LEFT_BEAK_EQUAL || op == T_RIGHT_BEAK || op == T_RIGHT_BEAK_EQUAL;

    if (!equality && !ordering) {
        return 99;
    }

    //BOOLTHEN -> Bool sa da porovnat iba operatormi == a != (vetva 'equality' nizsie)
    if (left == TYPE_UNKNOWN || right == TYPE_UNKNOWN) {
        return 6;
    }

    bool numbers = semantic_is_numeric(left) && semantic_is_numeric(right);
    bool strings = left == TYPE_STRING && right == TYPE_STRING;

    if (ordering) {
        if (!numbers && !strings) {
            return 6;
        }
    } else {
        if (!numbers && left != right) {
            return 6;
        }
    }

    *type_out = TYPE_BOOL;

    return 0;
}

//kontrola unarneho '-' / '+'
//0 -> operacia povolena
//6 -> typova chyba
//99 -> interna chyba
int semantic_unary_type(Token op, DataType operand, DataType *type_out) {
    if (type_out == NULL) {
        return 99;
    }

    *type_out = TYPE_UNKNOWN;

    if (op != T_MINUS && op != T_PLUS) {
        return 99;
    }

    if (!semantic_is_numeric(operand)) {
        return 6;
    }

    *type_out = operand;

    return 0;
}

//kontrola binarnej aritmetiky
//2 operandy INT -> INT
//aspon 1 operand DOUBLE -> DOUBLE
//sucet 2 STRINGOV -> STRING
//ostatne kombinacie -> chyba
//0 -> operacia platna
//6 -> nepovolena kombinacia typov
//99 -> interna chyba / nespravny operator
int semantic_arithmetic_type(Token op, DataType left, DataType right, DataType *type_out) {
    if (type_out == NULL) {
        return 99;
    }

    *type_out = TYPE_UNKNOWN;

    if (op != T_PLUS && op != T_MINUS && op != T_MULTIPLY && op != T_DIVIDE) {
        return 99;
    }

    if (op == T_PLUS && left == TYPE_STRING && right == TYPE_STRING) {
        *type_out = TYPE_STRING;
        return 0;
    }

    if (!semantic_is_numeric(left) || !semantic_is_numeric(right)) {
        return 6;
    }

    if (left == TYPE_DOUBLE || right == TYPE_DOUBLE) {
        *type_out = TYPE_DOUBLE;
    } else {
        *type_out = TYPE_INT;
    }

    return 0;
}

//overuje ci sa vyraz moze pouzit
//ako podmienka 'if' / 'while'
int semantic_check_condition(DataType type) { return type == TYPE_BOOL ? 0 : 6; }

//BOOLTHEN -> kontrola logickych operatorov
//'!' -> jeden operand Boolean (right sa nepouziva)
//'&&, ||' -> oba operandy Boolean
//0 -> vysledok je Boolean
//6 -> operand nie je Boolean
//99 -> interna chyba / nespravny operator
int semantic_logical_type(Token op, DataType left, DataType right, DataType *type_out) {
    if (type_out == NULL) {
        return 99;
    }

    *type_out = TYPE_UNKNOWN;

    if (op != T_NOT && op != T_AND && op != T_OR) {
        return 99;
    }

    if (left != TYPE_BOOL || (op != T_NOT && right != TYPE_BOOL)) {
        return 6;
    }

    *type_out = TYPE_BOOL;

    return 0;
}

//pridanie pomenovannych parametrov do tela funkcie
//pouzitie existujucej kontroly deklaracie
//0 -> parameter ulozeny
//4 -> v rozsahu uz existuje rovnake meno
//6 -> nepovoleny / neurceny typ parametra
//99 -> interna chyba
int semantic_declare_parameter(ScopeStack *stack, const char *name, DataType type) {
    return semantic_declare_variable(stack, name, type, type, false);
}

//pridanie casti vstavanych funkcii zo zadania
//ulozenie do globalnej tabulky
//slucka ich postupne registruje
//pri chybe ju odovzda volajucemu
int semantic_register_builtins(ScopeStack *stack) {
    static const struct {
        const char *name;
        DataType return_type;
        DataType param_types[3];
        size_t param_count;
    } builtins[] = {{"readLine", TYPE_STRING, {TYPE_UNKNOWN}, 0},
                    {"readInt", TYPE_INT, {TYPE_UNKNOWN}, 0},
                    {"readDouble", TYPE_DOUBLE, {TYPE_UNKNOWN}, 0},
                    {"readBoolean", TYPE_BOOL, {TYPE_UNKNOWN}, 0}, //BOOLTHEN

                    {"toInt", TYPE_INT, {TYPE_DOUBLE}, 1},
                    {"strLength", TYPE_INT, {TYPE_STRING}, 1},
                    {"subStr", TYPE_STRING, {TYPE_STRING, TYPE_INT, TYPE_INT}, 3},
                    {"ord", TYPE_INT, {TYPE_STRING, TYPE_INT}, 2},
                    {"chr", TYPE_STRING, {TYPE_INT}, 1}};

    size_t count = sizeof builtins / sizeof builtins[0];

    for (size_t i = 0; i < count; i++) {
        int result = semantic_declare_function(stack, builtins[i].name, builtins[i].return_type);

        if (result != 0) {
            return result;
        }

        Symbol *function = scope_find_current(stack, builtins[i].name);

        for (size_t j = 0; j < builtins[i].param_count; j++) {
            result = semantic_add_parameter(function, builtins[i].param_types[j]);

            if (result != 0) {
                return result;
            }
        }
    }

    static const struct {
        const char *name;
        DataType return_type;
    } any_builtins[] = {{"print", TYPE_UNIT}, {"toStr", TYPE_STRING}};

    size_t any_count = sizeof any_builtins / sizeof any_builtins[0];

    for (size_t i = 0; i < any_count; i++) {
        int result = semantic_declare_function(stack, any_builtins[i].name, any_builtins[i].return_type);

        if (result != 0) {
            return result;
        }

        Symbol *function = scope_find_current(stack, any_builtins[i].name);
        function->data.function.accepts_any_argument = true;
        function->data.function.param_count = 1;
    }

    return 0;
}

//overi ze:
//prave nekontrolujeme inu funkciu
//nachadzame sa v globalnom rozsahu
//odovzdany symbol patri do tohto globalneho rozsahu
//0 -> uspech
//99 -> interna chyba
int semantic_enter_function(SemanticContext *context, Symbol *function) {
    if (function == NULL || function->kind != SYMBOL_FUNCTION) {
        return 99;
    }

    if (context->current_function != NULL || context->function_scope != NULL) {
        return 99;
    }

    Scope *global = context->scopes.top;

    if (global == NULL || global->parent != NULL) {
        return 99;
    }

    if (symtable_find(&global->symbols, function->name) != function) {
        return 99;
    }

    if (!scope_push(&context->scopes)) {
        return 99;
    }

    context->current_function = function;
    context->function_scope = context->scopes.top;

    return 0;
}

//pred odchodom z funkcie musia byt zatvorene vnorene bloky
//0 -> rozsah tela bol uvolneny + navrat do globalneho rozsahu
//99 -> interna chyba
int semantic_leave_function(SemanticContext *context) {
    if (context->current_function == NULL || context->function_scope == NULL) {
        return 99;
    }

    if (context->scopes.top != context->function_scope) {
        return 99;
    }

    scope_pop(&context->scopes);
    context->current_function = NULL;
    context->function_scope = NULL;

    return 0;
}

//kontrola vysledku tela funkcie
//rozlisuje neuvedeny navratovy typ
//rozlisuje explicitny UNIT
//rozlisuje iny explicitny typ
//0 -> typ sme odvodili / vysledok vyhovuje
//6 -> vysledny typ je nepovoleny / neurceny / nekompatibilny
//99 -> interna chyba / chyba symbol funkcie / dostali sme premennu
int semantic_check_body_result(Symbol *function, DataType result_type) {
    if (function == NULL || function->kind != SYMBOL_FUNCTION) {
        return 99;
    }

    if (result_type == TYPE_UNKNOWN) {
        return 6;
    }

    FunctionInfo *info = &function->data.function;

    if (!info->has_explicit_return_type) {
        info->return_type = result_type;
        return 0;
    }

    if (info->return_type == TYPE_UNIT) {
        return 0;
    }

    return semantic_type_compatible(info->return_type, result_type) ? 0 : 6;
}

//Prevod uzla na nejaky konkretny typ
//Pri neuvedenom type -> TYPE_UNKNOWN
//99 -> nespravna struktura AST / pouzitie API
int semantic_read_type(const Node *node, DataType *type_out) {
    if (type_out == NULL) {
        return 99;
    }

    *type_out = TYPE_UNKNOWN;

    if (node == NULL || node->type != NODE_TYPE) {
        return 99;
    }

    if (node->value == NULL) {
        return 0;
    }

    if (strcmp(node->value, "Int") == 0) {
        *type_out = TYPE_INT;
    } else if (strcmp(node->value, "Double") == 0) {
        *type_out = TYPE_DOUBLE;
    } else if (strcmp(node->value, "String") == 0) {
        *type_out = TYPE_STRING;
    } else if (strcmp(node->value, "Unit") == 0) {
        *type_out = TYPE_UNIT;
    } else if (strcmp(node->value, "Boolean") == 0) {
        *type_out = TYPE_BOOL;
    } else {
        return 99;
    }

    return 0;
}

//Cita z AST a zapisuje do tabulky symbolov
//AST NEMENI A NEUVOLNUJE
//0 -> signatura zaregistrovana
//4 -> duplicitne meno / dalsia anotacia '@main'
//6 -> nepovoleny alebo neurceny typ parametra
//99 -> interna chyba
int semantic_register_function_ast(SemanticContext *context, const Node *node) {
    if (node == NULL || node->value == NULL) {
        return 99;
    }

    Scope *global = context->scopes.top;

    if (global == NULL || global->parent != NULL) {
        return 99;
    }

    const Node *params = NULL;
    const Node *type_node = NULL;

    if (node->type == NODE_FUNDEF && node->count == 3) {
        params = node->children[0];
        type_node = node->children[1];

        if (params == NULL || params->type != NODE_PARAMS) {
            return 99;
        }
    } else if (node->type == NODE_MAIN && node->count == 2) {
        type_node = node->children[0];
    } else {
        return 99;
    }

    DataType return_type;
    int result = semantic_read_type(type_node, &return_type);

    if (result != 0) {
        return result;
    }

    result = semantic_declare_function(&context->scopes, node->value, return_type);

    if (result != 0) {
        return result;
    }

    Symbol *function = scope_find_current(&context->scopes, node->value);

    //ulozime si uzol definicie, aby sme telo mohli analyzovat uz pri volani pred definiciou
    function->data.function.definition = (Node *)node;

    if (params != NULL) {
        for (size_t i = 0; i < params->count; i++) {
            const Node *param = params->children[i];

            if (param == NULL || param->type != NODE_PARAM || param->value == NULL || param->count != 1) {
                return 99;
            }

            DataType param_type;
            result = semantic_read_type(param->children[0], &param_type);

            if (result != 0) {
                return result;
            }

            result = semantic_add_parameter(function, param_type);

            if (result != 0) {
                return result;
            }
        }
    }

    if (node->type == NODE_MAIN) {
        return semantic_mark_main(context, function);
    }

    return 0;
}

//prechadza vsetky funkcie v AST a ulozi ich signatury do hash tabulky
//1. overi koren NODE_PROGRAM a globalny rozsah
//2. prejde jeho potomkov
//3. pre kazdeho zavola funkciu 'semantic_register_function_ast'
//4. pri prvej chybe ju vrati volajucemu
//0 -> uspesna registracia
//4 -> prebera z funkcie 'semantic_register_function'
//99 -> interna chyba (nespravny koren / rozsah)
int semantic_register_program(SemanticContext *context, const Node *program) {
    if (program == NULL || program->type != NODE_PROGRAM) {
        return 99;
    }

    Scope *global = context->scopes.top;

    if (global == NULL || global->parent != NULL) {
        return 99;
    }

    for (size_t i = 0; i < program->count; i++) {
        int result = semantic_register_function_ast(context, program->children[i]);

        if (result != 0) {
            return result;
        }
    }

    return 0;
}

//static -> do hlavicky nepridavam
//funkcia prevadza text operatora z AST na TOKEN
static int semantic_operator_token(const char *text, Token *token_out) {
    if (text == NULL || token_out == NULL) {
        return 99;
    }

    static const struct {
        const char *text;
        Token token;
    } operators[] = {{"+", T_PLUS},          {"-", T_MINUS},
                     {"*", T_MULTIPLY},      {"/", T_DIVIDE},
                     {"<", T_LEFT_BEAK},     {"<=", T_LEFT_BEAK_EQUAL},
                     {">", T_RIGHT_BEAK},    {">=", T_RIGHT_BEAK_EQUAL},
                     {"==", T_DOUBLE_EQUAL}, {"!=", T_NOT_EQUAL},
                     {"&&", T_AND},          {"||", T_OR}};

    size_t count = sizeof operators / sizeof operators[0];

    for (size_t i = 0; i < count; i++) {
        if (strcmp(text, operators[i].text) == 0) {
            *token_out = operators[i].token;
            return 0;
        }
    }

    return 99;
}

//true -> uzol predstavuje vyraz (ma hodnotu a ulozeny typ)
static bool semantic_is_expression_node(const Node *node) {
    if (node == NULL) {
        return false;
    }

    switch (node->type) {
    case NODE_INT:
    case NODE_DOUBLE:
    case NODE_STRING:
    case NODE_UNIT:
    case NODE_IDENTIFIER:
    case NODE_UNARY_MINUS:
    case NODE_BINOP:
    case NODE_FUNCALL:
    case NODE_INT2FLOAT:
    case NODE_BOOL:
    case NODE_NOT:
        return true;

    default:
        return false;
    }
}

//implicitna konverzia pre generator
//ak sa ocakava Double a vyraz je typu Int -> obali ho uzlom NODE_INT2FLOAT
//slot -> adresa miesta v rodicovi kde je uzol ulozeny (napr. &node->children[0])
//volat az po uspesnom urceni typu vyrazu (pouziva 'data_type')
static void semantic_coerce(Node **slot, DataType expected) {
    if (slot == NULL || *slot == NULL) {
        return;
    }

    Node *child = *slot;

    if (expected != TYPE_DOUBLE || child->data_type != TYPE_INT) {
        return;
    }

    Node *conversion = node_new(NODE_INT2FLOAT, NULL);
    node_add(conversion, child);
    conversion->data_type = TYPE_DOUBLE;
    *slot = conversion;
}

//PARAMLISTS -> porovna tvar zoznamov argumentov volania s tvarom zoznamov parametrov funkcie
//tvar je retazec s poctom prvkov v kazdom zozname, napr. "1,1,1" alebo "" (bez zoznamu)
//args->value == NULL -> volanie vytvorene prekladacom (napr. valmem), tvar sa nekontroluje
//vstavane funkcie a funkcie bez ulozeneho tvaru maju jeden zoznam s 'param_count' prvkami
//true -> pocet zoznamov aj pocet argumentov v kazdom z nich sedi
static bool semantic_call_shape_matches(const Symbol *function, const Node *args) {
    if (args->value == NULL) {
        return true;
    }

    const Node *definition = function->data.function.definition;

    if (definition != NULL && definition->type == NODE_FUNDEF && definition->count == 3 &&
        definition->children[0] != NULL && definition->children[0]->value != NULL) {
        return strcmp(definition->children[0]->value, args->value) == 0;
    }

    char expected[32];
    snprintf(expected, sizeof expected, "%zu", function->data.function.param_count);

    return strcmp(expected, args->value) == 0;
}

//PARAMLISTS -> identifikator oznacujuci funkciu sa prepise na volanie bez zoznamu argumentov
//uzol sa zmeni priamo v AST na NODE_FUNCALL s prazdnym NODE_ARGS -> generator ho spracuje ako bezne volanie
//kazde pouzitie mena vyhodnoti telo funkcie znovu
//0 -> uspech
//5 -> funkcia ma aspon jeden zoznam parametrov (napr. 'foo' pri 'def foo(): Int')
//99 -> interna chyba
static int semantic_parameterless_call(const ScopeStack *stack, Node *node, DataType *type_out) {
    if (node->count != 0) {
        return 99;
    }

    node->type = NODE_FUNCALL;
    node->var_id = 0;
    node_add(node, node_new(NODE_ARGS, ""));

    return semantic_call_type(stack, node, type_out);
}

//Druhy priechod
//Urcovanie typu z AST
//Najprv tu su iba literaly a identifikatory
//Potom sa doplni dalsie
//pri miesani Int a Double v binarnej operacii obali Int operand konverziou
//identifikator prevezme 'var_id' najblizsej deklaracie
//identifikator oznacujuci funkciu sa prepise na volanie bez zoznamu argumentov (PARAMLISTS)
//0 -> uspesne urceny typ
//3 -> pouzita premenna existuje
//6 -> meno neoznacuje premennu alebo jej typ nie je urceny
//99 -> interna chyba / zatial nepodporovany typ
static int semantic_expression_type_impl(const ScopeStack *stack, Node *node, DataType *type_out) {
    if (type_out == NULL) {
        return 99;
    }

    *type_out = TYPE_UNKNOWN;

    if (stack == NULL || node == NULL) {
        return 99;
    }

    // Calls can appear anywhere an expression is accepted (including another
    // call's arguments), so route them through the same signature/type checks.
    if (node->type == NODE_FUNCALL) {
        return semantic_call_type(stack, node, type_out);
    }

    //pridanie rozpoznania unarneho minusu
    //najprv rekurzivne zistim typ 'x' cez hash
    //potom existujuca 'semantic_unary_type'
    //overi ze ide o cislo
    if (node->type == NODE_UNARY_MINUS) {
        if (node->count != 1 || node->children == NULL) {
            return 99;
        }

        DataType operand_type;
        int result = semantic_expression_type(stack, node->children[0], &operand_type);

        if (result != 0) {
            return result;
        }

        return semantic_unary_type(T_MINUS, operand_type, type_out);
    }

    //pridanie binarnych vyrazov
    if (node->type == NODE_BINOP) {
        if (node->count != 2 || node->children == NULL) {
            return 99;
        }

        Token op;
        int result = semantic_operator_token(node->value, &op);

        if (result != 0) {
            return result;
        }

        DataType left_type;
        DataType right_type;

        result = semantic_expression_type(stack, node->children[0], &left_type);

        if (result != 0) {
            return result;
        }

        result = semantic_expression_type(stack, node->children[1], &right_type);

        if (result != 0) {
            return result;
        }

        if (op == T_PLUS || op == T_MINUS || op == T_MULTIPLY || op == T_DIVIDE) {
            result = semantic_arithmetic_type(op, left_type, right_type, type_out);
        } else if (op == T_AND || op == T_OR) {
            result = semantic_logical_type(op, left_type, right_type, type_out);
        } else {
            result = semantic_comparison_type(op, left_type, right_type, type_out);
        }

        //Int a Double v jednom vyraze -> Int operand sa prevedie na Double
        if (result == 0 && semantic_is_numeric(left_type) && semantic_is_numeric(right_type)) {
            semantic_coerce(&node->children[0], right_type);
            semantic_coerce(&node->children[1], left_type);
        }

        return result;
    }

    //BOOLTHEN -> negacia '!'
    if (node->type == NODE_NOT) {
        if (node->count != 1 || node->children == NULL) {
            return 99;
        }

        DataType operand_type;
        int result = semantic_expression_type(stack, node->children[0], &operand_type);

        if (result != 0) {
            return result;
        }

        return semantic_logical_type(T_NOT, operand_type, TYPE_UNKNOWN, type_out);
    }

    //pridanie kontroly pre NODE_UNIT
    if (node->type == NODE_UNIT) {
        if (node->count != 0) {
            return 99;
        }

        *type_out = TYPE_UNIT;
        return 0;
    }

    if (node->count != 0 || node->value == NULL) {
        return 99;
    }

    switch (node->type) {
    case NODE_INT:
        *type_out = TYPE_INT;
        return 0;

    case NODE_DOUBLE:
        *type_out = TYPE_DOUBLE;
        return 0;

    case NODE_BOOL: //BOOLTHEN -> literal true / false
        *type_out = TYPE_BOOL;
        return 0;

    case NODE_STRING:
        *type_out = TYPE_STRING;
        return 0;

    case NODE_IDENTIFIER: {
        //PARAMLISTS -> meno funkcie bez zatvoriek je volanie funkcie bez zoznamu parametrov
        Symbol *symbol = scope_find(stack, node->value);

        if (symbol != NULL && symbol->kind == SYMBOL_FUNCTION) {
            return semantic_parameterless_call(stack, node, type_out);
        }

        int result = semantic_get_variable_type(stack, node->value, type_out);

        //po uspechu symbol existuje -> prevezmem cislo najblizsej deklaracie
        if (result == 0) {
            node->var_id = scope_find(stack, node->value)->data.variable.id;
        }

        return result;
    }

    default:
        return 99;
    }
}

//zabezpecuje ulozenie typu pre generator
//typ sa ulozi do celeho vyrazu aj do kazdej jeho casti
//napr. pri 'a + 1' dostane typ uzol '+', aj 'a', aj '1'
int semantic_expression_type(const ScopeStack *stack, Node *node, DataType *type_out) {
    if (node != NULL) {
        node->data_type = TYPE_UNKNOWN;
    }

    int result = semantic_expression_type_impl(stack, node, type_out);

    if (result == 0) {
        node->data_type = *type_out;
    }

    return result;
}

//typovanie vyrazov pri deklaracii premennej z AST
//1. precita uvedeny typ -> pri neuvedenom = TYPE_UNKNOWN
//2. zisti typ inicializacneho vyrazu
//3. 'semantic_declare_variable' overi kompatibilitu + vlozi symbol do hash tabulky
//4. do uzla VAR/VAL ulozi vysledny typ (uvedeny alebo odvodeny) a 'var_id'
//5. Int inicializaciu Double premennej obali konverziou
//0 -> uspech
//3 -> nedefinovane meno v inicializacii
//4 -> redefinicia
//6 -> typova chyba
//99 -> interna chyba
int semantic_declare_variable_ast(ScopeStack *stack, Node *node) {
    if (stack == NULL || node == NULL) {
        return 99;
    }

    if ((node->type != NODE_VAR && node->type != NODE_VAL) || node->value == NULL || node->count != 2 ||
        node->children == NULL) {
        return 99;
    }

    DataType declared_type;
    int result = semantic_read_type(node->children[0], &declared_type);

    if (result != 0) {
        return result;
    }

    DataType value_type;
    result = semantic_value_type(stack, node->children[1], &value_type);

    if (result != 0) {
        return result;
    }

    result = semantic_declare_variable(stack, node->value, declared_type, value_type, node->type == NODE_VAR);

    if (result != 0) {
        return result;
    }

    DataType variable_type = declared_type != TYPE_UNKNOWN ? declared_type : value_type;
    node->data_type = variable_type;
    node->var_id = scope_find_current(stack, node->value)->data.variable.id;
    semantic_coerce(&node->children[1], variable_type);

    return 0;
}

//odvodenie navratoveho typu funkcie, ktora sa vola skor nez je definovana
//telo volanej funkcie analyzujeme hned v globalnom rozsahu
//po analyze obnovime kontext volajucej funkcie
//0 -> navratovy typ sme odvodili
//6 -> rekurzia bez explicitneho navratoveho typu alebo chyba definicia funkcie
//inak vraciame chybu z analyzy tela volanej funkcie
int semantic_infer_function(Symbol *function) {
    SemanticContext *context = semantic_active_context;

    if (context == NULL || function->data.function.definition == NULL ||
        function->data.function.state == FN_IN_PROGRESS) {
        return 6;
    }

    SemanticContext saved = *context;
    Scope *global = context->scopes.top;
    while (global->parent != NULL) {
        global = global->parent;
    }

    context->current_function = NULL;
    context->function_scope = NULL;
    context->scopes.top = global;

    int result = semantic_function_body(context, function->data.function.definition);

    context->current_function = saved.current_function;
    context->function_scope = saved.function_scope;
    context->scopes.top = saved.scopes.top;
    return result;
}

//kontrola volania funkcie z AST
//najde volanu funkciu v hash tabulke
//zisti typy argumentov + ulozi ich do docasneho pola
//overi tvar zoznamov argumentov (PARAMLISTS)
//zavola 'semantic_check_call'
//uvolni docasne pole
//Int argument pre Double parameter obali konverziou
//odovzda navratovy typ funkcie + ulozi ho do uzla volania
//0 -> uspech
//3 -> nedefinovane meno
//5 -> chybne argumenty
//6 -> typova chyba
//99 -> interna chyba
int semantic_call_type(const ScopeStack *stack, Node *node, DataType *type_out) {
    if (type_out == NULL) {
        return 99;
    }

    *type_out = TYPE_UNKNOWN;

    if (node != NULL) {
        node->data_type = TYPE_UNKNOWN;
    }

    if (stack == NULL || stack->top == NULL || node == NULL) {
        return 99;
    }

    if (node->type != NODE_FUNCALL || node->value == NULL || node->count != 1 || node->children == NULL) {
        return 99;
    }

    Node *args = node->children[0];

    if (args == NULL || args->type != NODE_ARGS) {
        return 99;
    }

    if (args->count > 0 && args->children == NULL) {
        return 99;
    }

    // kontroluje ci je vytvoreny uzol pre valmem extension
    bool is_valmem_to_int = strcmp(node->value, "$valmem_toInt") == 0;
    bool is_valmem_floor = strcmp(node->value, "$valmem_floor") == 0;
    if (is_valmem_to_int || is_valmem_floor) {
        if (args->count != 1) {
            return 99;
        }

        DataType receiver_type;
        int result = semantic_expression_type(stack, args->children[0], &receiver_type); //zisti typ vyrazu napr cislo.floor
        if (result != 0) {
            return result;
        }
        if (receiver_type != TYPE_DOUBLE) { //ak neprevadzame double 
            return 5;
        }

        *type_out = is_valmem_to_int ? TYPE_INT : TYPE_DOUBLE; //na int vrati int inak zaokruhli
        node->data_type = *type_out;
        return 0;
    }

    Symbol *function = scope_find(stack, node->value);

    if (function == NULL) {
        return 3;
    }

    if (function->kind != SYMBOL_FUNCTION) {
        return 6;
    }

    if (args->count > SIZE_MAX / sizeof(DataType)) {
        return 99;
    }

    DataType *types = NULL;

    if (args->count > 0) {
        types = malloc(args->count * sizeof *types);

        if (types == NULL) {
            return 99;
        }
    }

    for (size_t i = 0; i < args->count; i++) {
        Node *arg = args->children[i];

        if (arg == NULL || !semantic_is_expression_node(arg)) {
            free(types);
            return 99;
        }

        int result = semantic_expression_type(stack, arg, &types[i]);

        if (result != 0) {
            free(types);
            return result;
        }
    }

    //PARAMLISTS -> zly pocet zoznamov alebo zle rozdelenie argumentov
    if (!semantic_call_shape_matches(function, args)) {
        free(types);
        return 5;
    }

    int result = semantic_check_call(stack, node->value, types, args->count);
    free(types);

    if (result != 0) {
        return result;
    }

    //funkcia bez uvedeneho typu este nebola analyzovana, typ odvodime analyzou jej tela
    //pri rekurzii je funkcia v stave FN_IN_PROGRESS, vtedy chybu 6 vrati kontrola nizsie
    if (function->data.function.return_type == TYPE_UNKNOWN && function->data.function.state == FN_PENDING) {
        result = semantic_infer_function(function);

        if (result != 0) {
            return result;
        }
    }

    if (function->data.function.return_type == TYPE_UNKNOWN) {
        return 6;
    }

    //Int argument pre Double parameter -> konverzia
    if (!function->data.function.accepts_any_argument) {
        for (size_t i = 0; i < args->count; i++) {
            semantic_coerce(&args->children[i], function->data.function.param_types[i]);
        }
    }

    *type_out = function->data.function.return_type;
    node->data_type = *type_out;
    return 0;
}

//funkcia vdaka ktore rozlisujeme ci hodnota je vyraz alebo volanie funkcie
//MOZE SA ROZSIRIT A FUNGOVAT AKO ROZSIRENIE FUNEXP
//teraz mi to bude kontrolovat iba val x = readInt() -> priklad
//0 -> uspech
//3 -> nedefinovane meno
//5 -> chybne argumenty
//6 -> typova chyba
//99 -> interna chyba
int semantic_value_type(const ScopeStack *stack, Node *node, DataType *type_out) {
    if (type_out == NULL) {
        return 99;
    }

    *type_out = TYPE_UNKNOWN;

    if (stack == NULL || node == NULL) {
        return 99;
    }

    if (node->type == NODE_FUNCALL) {
        return semantic_call_type(stack, node, type_out);
    }

    return semantic_expression_type(stack, node, type_out);
}

//priradenia z AST
//najprv zistim typ pravej strany pomocou 'semantic_value_type'
//tym padom mame podporene vyrazy + volanie funkcie
//do uzla ASSIGN ulozi typ a 'var_id' cielovej premennej
//Int hodnotu do Double premennej obali konverziou
//0 -> uspech
//3 -> nedefinovane meno
//5 -> chybne argumenty
//6 -> typova chyba
//7 -> pokus o zapis do 'val' alebo parametra
//99 -> interna chyba
int semantic_check_assignment_ast(const ScopeStack *stack, Node *node) {
    if (stack == NULL || node == NULL) {
        return 99;
    }

    if (node->type != NODE_ASSIGN || node->value == NULL || node->count != 1 || node->children == NULL) {
        return 99;
    }

    DataType value_type;

    int result = semantic_value_type(stack, node->children[0], &value_type);

    if (result != 0) {
        return result;
    }

    result = semantic_check_assignment(stack, node->value, value_type);

    if (result != 0) {
        return result;
    }

    //po uspesnej kontrole symbol urcite existuje a je premenna
    DataType variable_type = scope_find(stack, node->value)->data.variable.type;
    node->data_type = variable_type;
    node->var_id = scope_find(stack, node->value)->data.variable.id;
    semantic_coerce(&node->children[0], variable_type);

    return 0;
}

//kontrola pre return z AST
//'return', 'return x', 'return readInt()'
//'return' reprezentujem hodnotou typu UNIT
//kontrola zabezpeci ze je povoleny iba vo funkcii s explicitnym navratovym typom
//pri navrate s hodnotou pouzivam 'semantic_value_type' -> vyraz i volanie funkcie
//Int hodnotu vo funkcii s navratovym typom Double obali konverziou
//do uzla RETURN ulozi typ vracanej hodnoty (po pripadnej konverzii)
//0 -> navrat povoleny
//6 -> chyba explicitny navratovy typ / typovo nevyhovuje
//10 -> 'return' mimo aktualnej funkcie
//99 -> interna chyba
int semantic_check_return_ast(const SemanticContext *context, Node *node) {
    if (context == NULL || node == NULL) {
        return 99;
    }

    if (node->type != NODE_RETURN || node->count > 1) {
        return 99;
    }

    if (node->count == 1 && node->children == NULL) {
        return 99;
    }

    if (context->current_function == NULL) {
        return 10;
    }

    DataType value_type = TYPE_UNIT;

    if (node->count == 1) {
        int result = semantic_value_type(&context->scopes, node->children[0], &value_type);

        if (result != 0) {
            return result;
        }
    }

    int result = semantic_check_return(context->current_function, value_type);

    if (result != 0) {
        return result;
    }

    if (node->count == 1) {
        semantic_coerce(&node->children[0], context->current_function->data.function.return_type);
        node->data_type = node->children[0]->data_type;
    } else {
        node->data_type = TYPE_UNIT;
    }

    return 0;
}

//spojenie kontrol do spracovania jedneho prikazu
//rozlisuje ci prikaz umoznuje pokracovat dalej
//pri 'return' ukoncuje vykonavanie
int semantic_statement(SemanticContext *context, Node *node, SemanticFlow *flow_out) {
    if (flow_out == NULL) {
        return 99;
    }

    flow_out->type = TYPE_UNKNOWN;
    flow_out->falls_through = true;
    flow_out->requires_explicit_unit = false;

    if (context == NULL || node == NULL) {
        return 99;
    }

    int result;

    switch (node->type) {
    case NODE_VAR:
    case NODE_VAL:
        result = semantic_declare_variable_ast(&context->scopes, node);

        if (result != 0) {
            return result;
        }

        flow_out->type = TYPE_UNIT;
        return 0;

    case NODE_ASSIGN:
        result = semantic_check_assignment_ast(&context->scopes, node);

        if (result != 0) {
            return result;
        }

        flow_out->type = TYPE_UNIT;
        return 0;

    case NODE_RETURN:
        result = semantic_check_return_ast(context, node);

        if (result != 0) {
            return result;
        }

        flow_out->falls_through = false;
        return 0;

    case NODE_INT:
    case NODE_DOUBLE:
    case NODE_STRING:
    case NODE_UNIT:
    case NODE_IDENTIFIER:
    case NODE_UNARY_MINUS:
    case NODE_BINOP:
    case NODE_FUNCALL:
    case NODE_BOOL:
    case NODE_NOT: {
        DataType type;
        result = semantic_value_type(&context->scopes, node, &type);

        if (result != 0) {
            return result;
        }

        if (type == TYPE_UNKNOWN) {
            return 6;
        }

        flow_out->type = type;
        return 0;
    }

    case NODE_IF:
        return semantic_if(context, node, flow_out);

    case NODE_WHILE:
        return semantic_while(context, node, flow_out);

    default:
        return 99;
    }
}

//prechod celym blokom
//postupne kontroluje prikazy
//spaja informacie o vysledky a pokracovani vykonavania
//'new_scope' -> false - pre telo funkcie
//            -> true - pre vnoreny blok
int semantic_block(SemanticContext *context, Node *node, bool new_scope, SemanticFlow *flow_out) {
    if (flow_out == NULL) {
        return 99;
    }

    flow_out->type = TYPE_UNKNOWN;
    flow_out->falls_through = true;
    flow_out->requires_explicit_unit = false;

    if (context == NULL || node == NULL) {
        return 99;
    }

    if (node->type != NODE_BLOCK || node->count == 0 || node->children == NULL) {
        return 99;
    }

    if (context->scopes.top == NULL) {
        return 99;
    }

    if (new_scope && !scope_push(&context->scopes)) {
        return 99;
    }

    SemanticFlow block_flow = {.type = TYPE_UNIT, .falls_through = true, .requires_explicit_unit = false};

    for (size_t i = 0; i < node->count; i++) {
        SemanticFlow statement_flow;
        int result = semantic_statement(context, node->children[i], &statement_flow);

        if (result != 0) {
            if (new_scope) {
                scope_pop(&context->scopes);
            }

            return result;
        }

        if (block_flow.falls_through) {
            block_flow = statement_flow;
        }
    }

    if (new_scope) {
        scope_pop(&context->scopes);
    }

    *flow_out = block_flow;
    return 0;
}

//if -> troch potomkov = podmienka, blok 'then', blok 'else'
//cely if ukoncuje vykonavanie iba vtedy ked ho ukoncuju obe vetvy
int semantic_if(SemanticContext *context, Node *node, SemanticFlow *flow_out) {
    if (flow_out == NULL) {
        return 99;
    }

    flow_out->type = TYPE_UNKNOWN;
    flow_out->falls_through = true;
    flow_out->requires_explicit_unit = false;

    if (context == NULL || node == NULL) {
        return 99;
    }

    if (node->type != NODE_IF || node->count != 3 || node->children == NULL) {
        return 99;
    }

    DataType condition_type;
    int result = semantic_expression_type(&context->scopes, node->children[0], &condition_type);

    if (result != 0) {
        return result;
    }

    result = semantic_check_condition(condition_type);

    if (result != 0) {
        return result;
    }

    SemanticFlow then_flow;
    result = semantic_block(context, node->children[1], true, &then_flow);

    if (result != 0) {
        return result;
    }

    SemanticFlow else_flow;
    result = semantic_block(context, node->children[2], true, &else_flow);

    if (result != 0) {
        return result;
    }

    flow_out->falls_through = then_flow.falls_through || else_flow.falls_through;

    if (!flow_out->falls_through) {
        return 0;
    }

    flow_out->type = TYPE_UNIT;
    flow_out->requires_explicit_unit =
        (then_flow.falls_through && (then_flow.type != TYPE_UNIT || then_flow.requires_explicit_unit)) ||
        (else_flow.falls_through && (else_flow.type != TYPE_UNIT || else_flow.requires_explicit_unit));

    return 0;
}

//ma dvoch potomkov -> podmienku, telo
//moze vykonat nula iteracii
//pri return v jeho tele ponecham 'falls_through = true'
//vysledok cyklu je UNIT -> vysledna hodnota jeho tela sa zahodi
int semantic_while(SemanticContext *context, Node *node, SemanticFlow *flow_out) {
    if (flow_out == NULL) {
        return 99;
    }

    flow_out->type = TYPE_UNKNOWN;
    flow_out->falls_through = true;
    flow_out->requires_explicit_unit = false;

    if (context == NULL || node == NULL) {
        return 99;
    }

    if (node->type != NODE_WHILE || node->count != 2 || node->children == NULL) {
        return 99;
    }

    DataType condition_type;
    int result = semantic_expression_type(&context->scopes, node->children[0], &condition_type);

    if (result != 0) {
        return result;
    }

    result = semantic_check_condition(condition_type);

    if (result != 0) {
        return result;
    }

    SemanticFlow body_flow;
    result = semantic_block(context, node->children[1], true, &body_flow);

    if (result != 0) {
        return result;
    }

    flow_out->type = TYPE_UNIT;
    return 0;
}

//spaja existujuce kontroly parametrov, blokov a navratov
//otvori rozsah tela
//vlozi parametre ako nemodifikovatelne premenne (do PARAM ulozi typ a 'var_id')
//skontroluje telo
//overi alebo odvodi jeho vysledny typ
//Int vysledok tela pri navratovom type Double obali konverziou
//do FUNDEF/MAIN ulozi navratovy typ funkcie
//zatvori rozsah pri chybe
//zaverecny riadok zachova povodnu chybu analyzy
//ak analyza presla -> vrati vysledok zatvorenia rozsahu
int semantic_function_body(SemanticContext *context, Node *node) {
    if (context == NULL || node == NULL || node->value == NULL) {
        return 99;
    }

    if (node->children == NULL) {
        return 99;
    }

    const Node *params = NULL;
    Node *body = NULL;
    Node **body_slot = NULL; //miesto tela v rodicovi -> kvoli konverzii vysledku

    if (node->type == NODE_FUNDEF && node->count == 3) {
        params = node->children[0];
        body = node->children[2];
        body_slot = &node->children[2];

        if (params == NULL || params->type != NODE_PARAMS || (params->count > 0 && params->children == NULL)) {
            return 99;
        }
    } else if (node->type == NODE_MAIN && node->count == 2) {
        body = node->children[1];
        body_slot = &node->children[1];
    } else {
        return 99;
    }

    if (body == NULL) {
        return 99;
    }

    Symbol *function = scope_find_current(&context->scopes, node->value);

    //telo uz bolo analyzovane pri skorsom volani funkcie
    //druha analyza by konverzie vlozila dvakrat
    if (function != NULL && function->kind == SYMBOL_FUNCTION) {
        if (function->data.function.state == FN_DONE) {
            return 0;
        }
        function->data.function.state = FN_IN_PROGRESS;
    }

    int result = semantic_enter_function(context, function);

    if (result != 0) {
        return result;
    }

    if (params != NULL) {
        for (size_t i = 0; i < params->count; i++) {
            Node *param = params->children[i];

            if (param == NULL || param->type != NODE_PARAM || param->value == NULL || param->count != 1 ||
                param->children == NULL) {
                result = 99;
                break;
            }

            DataType type;
            result = semantic_read_type(param->children[0], &type);

            if (result != 0) {
                break;
            }

            result = semantic_declare_parameter(&context->scopes, param->value, type);

            if (result != 0) {
                break;
            }

            param->data_type = type;
            param->var_id = scope_find_current(&context->scopes, param->value)->data.variable.id;
        }
    }

    SemanticFlow flow = {.type = TYPE_UNKNOWN, .falls_through = true, .requires_explicit_unit = false};

    if (result == 0) {
        if (body->type == NODE_BLOCK) {
            result = semantic_block(context, body, false, &flow);
        } else {
            result = semantic_statement(context, body, &flow);
        }
    }

    if (result == 0 && flow.falls_through) {
        const FunctionInfo *info = &function->data.function;

        if (flow.requires_explicit_unit && (!info->has_explicit_return_type || info->return_type != TYPE_UNIT)) {
            result = 6;
        } else {
            result = semantic_check_body_result(function, flow.type);
        }

        //vysledok tela je posledny prikaz -> Int vysledok Double funkcie sa prevedie
        if (result == 0) {
            Node **last_slot = body->type == NODE_BLOCK ? &body->children[body->count - 1] : body_slot;

            if (semantic_is_expression_node(*last_slot)) {
                semantic_coerce(last_slot, info->return_type);
            }
        }
    }

    //navratovy typ funkcie (uvedeny alebo odvodeny z tela)
    if (result == 0) {
        node->data_type = function->data.function.return_type;
    }

    if (result == 0) {
        function->data.function.state = FN_DONE;
    }

    int leave_result = semantic_leave_function(context);

    return result != 0 ? result : leave_result;
}

//vstup do semantickej analyzy programu
//riadi existujuce mensie kontroly
int semantic_analyze(Node *program) {
    if (program == NULL || program->type != NODE_PROGRAM) {
        return 99;
    }

    SemanticContext context;
    int result = semantic_init(&context);

    if (result != 0) {
        return result;
    }

    semantic_active_context = &context;
    result = semantic_register_program(&context, program);

    if (result == 0) {
        for (size_t i = 0; i < program->count; i++) {
            result = semantic_function_body(&context, program->children[i]);

            if (result != 0) {
                break;
            }
        }
    }

    if (result == 0) {
        result = semantic_finalize_main(&context);
    }

    semantic_active_context = NULL;
    semantic_free(&context);

    return result;
}
