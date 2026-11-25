//  +---------------------------------------------+
//  | @brief Hlavny subor pre syntakticku analyzu
//  | @date 17. 10. 2026
//  | @authors Tym xplaskj00
//  +---------------------------------------------+

#include "parser.h"
#include "errors.h"
#include "expressions.h"
#include "scanner.h"

// +----------------------------------------------------------------------------------------------------------------------------------------------------+
// | PRAVIDLA GRAMATIKY
// | {} = volitelne
// | ✓ PROGRAM         :: PROLOG, {FUNDEF}, MAINFUN, {FUNDEF}
// | ✓ PROLOG          :: KW_IMPORT, "ifj26.*", T_EOL
// | ✓ MAINFUN         :: "@main", {EOL}, KW_DEF, T_IDENTIFICATOR, T_LEFT_BRACKET, T_RIGHT_BRACKET, T_COLON, TYPE, T_EQUAL, T_EOL, BLOCK
// | ✓ FUNDEF          :: KW_DEF, T_IDENTIFICATOR, {PARAM_LIST}, T_COLON, TYPE, T_EQUAL, ((T_EOL, BLOCK) | EXPR | FUNCALL)
// | ✓ PARAM_LIST      :: T_LEFT_BRACKET, {PARAMS}, T_RIGHT_BRACKET
// | ✓ BLOCK           :: STATEMENT, NEXT_STATEMENT, T_EOL
// | ✓ STATEMENT       :: VAR | VAL | FUNCALL | KW_RETURN | IF | WHILE | ASSIGN | EXPR
// | ✓ FUNCALL         :: T_IDENTIFICATOR, ARG_LIST, {ARG_LIST}
// | ✓ ARG_LIST        :: T_LEFT_BRACKET, ARGS, T_RIGHT_BRACKET
// | ✓ TYPE		       :: KW_STRING | KW_UNIT | KW_INT | KW_DOUBLE | KW_BOOLEAN
// | ✓ PARAMS		   :: eps | (T_IDENTIFICATOR, T_COLON, TYPE), {NEXT_PARAMS}
// | ✓ ARGS		       :: eps | (T_IDENTIFICATOR, {NEXT_ARGS})
// | ✓ IF		       :: KW_IF, EXPR, KW_THEN, T_EOL, BLOCK, {KW_ELSE, ((T_EOL, BLOCK) | IF)}   (else zarovnane s if)
// | ✓ WHILE		   :: KW_WHILE, EXPR, KW_DO, T_EOL, BLOCK
// | ✓ ASSIGN	       :: T_IDENTIFICATOR, T_EQUAL, EXPR | FUNCALL
// | ✓ VAR		       :: KW_VAR, T_IDENTIFICATOR, {T_COLON, TYPE}, T_EQUAL, (EXPR | FUNCALL)
// | ✓ VAL		       :: KW_VAL, T_IDENTIFICATOR, {T_COLON, TYPE}, T_EQUAL, (EXPR | FUNCALL)
// | ✓ EXPR		       :: PSA
// +-----------------------------------------------------------------------------------------------------------------------------------------------------+

// +---------------------------------------------------+
// | @brief Vrati aktualny token a posunie sa na dalsi
// +---------------------------------------------------+
Token consume(Parser *parser) {
    Token token = parser->current_token;
    parser->previous_token = token;

    if (token != T_EOF && token != T_ERROR && token != T_INTERNAL_ERROR) {
        parser->current_token = (Token)get_token(parser->scanner, &parser->token_attribute);

        if (parser->current_token == T_ERROR) {
            parser->error_code = 1;
            lexer_error(parser->scanner);
        }
    }

    return token;
}

// +------------------------------------------------------------------+
// | @brief Skontroluje ci je aktualny token rovnaky ako zadany token
// +------------------------------------------------------------------+
bool check(const Parser *parser, Token token) { return parser->current_token == token; }

// +-------------------------------------------------------------------------------------------------------------+
// | @brief Skontroluje, ci je aktualny token rovnaky ako zadany token. Ak ano, spotrebuje ho a posunie sa dalej
// +-------------------------------------------------------------------------------------------------------------+
bool match(Parser *parser, Token token) {
    if (!check(parser, token))
        return false;

    consume(parser);

    return true;
}

// +-----------------------------------------------------------------------------------------------------------------------------------+
// | @brief Skontroluje, ci je aktualny token rovnaky ako zadany token. Ak ano, spotrebuje ho a posunie sa dalej. Ak nie, vypise chybu
// +-----------------------------------------------------------------------------------------------------------------------------------+
int expect(Parser *parser, Token token) {
    if (!match(parser, token)) {
        return syntax_error(parser, token_to_text(token));
    }

    return 0;
}

int parse_block(Parser *parser, Node **out);
int parse_statement(Parser *parser, Node **out);
int parse_next_statement(Parser *parser, Node *block, size_t block_indent);
int parse_if(Parser *parser, Node **out);
int parse_while(Parser *parser, Node **out);
int parse_var(Parser *parser, Node **out);
int parse_val(Parser *parser, Node **out);

// +---------------------------------------------+
// | @brief Prevedie token typu na textovy nazov
// +---------------------------------------------+
static const char *type_name(Token token) {
    switch (token) {
    case KW_STRING:
        return "String";
    case KW_UNIT:
        return "Unit";
    case KW_INT:
        return "Int";
    case KW_DOUBLE:
        return "Double";
    case KW_BOOLEAN:
        return "Boolean";
    default:
        return NULL;
    }
}

// +----------------------------------------------------+
// | @brief Nastavi pociatocny stav a nacita prvy token
// +----------------------------------------------------+
int parser_init(Parser *parser, Scanner *scanner, String *attribute) {
    parser->scanner = scanner;
    parser->previous_token = T_ERROR;
    parser->error_code = 0;
    parser->allow_unit_expression = false;
    parser->ast = NULL;
    parser->current_token = (Token)get_token(scanner, attribute);
    parser->token_attribute = *attribute; // kopia az po get_token, inak by ukazovatel na buffer po realloc visel

    if (parser->current_token == T_ERROR) {
        parser->error_code = 1;
        lexer_error(parser->scanner);
    }

    return parser->current_token == T_INTERNAL_ERROR ? 1 : 0;
}

// +-----------------------------------------------------------------+
// | @brief Spracuje token predstavujuci typ a vytvori pren uzol AST
// +-----------------------------------------------------------------+
int parse_type(Parser *parser, Node **out) {
    *out = NULL;

    switch (parser->current_token) {
    case KW_STRING:
    case KW_UNIT:
    case KW_INT:
    case KW_DOUBLE:
    case KW_BOOLEAN:
        *out = node_new(NODE_TYPE, type_name(parser->current_token));
        consume(parser);
        return 0;

    default:
        return syntax_error(parser, "typ String, Unit, Int, Double alebo Boolean");
    }
}

// +----------------------------------------------------------------+
// | Kontroluje ci na zaciatku programu je povinny "import ifj26.*"
// +----------------------------------------------------------------+
int parse_prolog(Parser *parser) {
    if (expect(parser, KW_IMPORT) != 0)
        return 2;

    if (!check(parser, T_IDENTIFICATOR) || strcmp(parser->token_attribute.str, "ifj26") != 0) {
        return syntax_error(parser, "ifj26");
    }

    consume(parser);

    if (expect(parser, T_DOT) != 0 || expect(parser, T_MULTIPLY) != 0 || expect(parser, T_EOL) != 0)
        return 2;

    return 0;
}

// +-------------------------------------------------------------------------------+
// | @brief Spracuje dalsie parametre oddelene ciarkami a prida ich do uzla params
// +-------------------------------------------------------------------------------+
int parse_next_params(Parser *parser, Node *params) {
    if (!match(parser, T_COMMA))
        return 0;

    Node *param = node_new(NODE_PARAM, parser->token_attribute.str);
    Node *type = NULL;

    if (expect(parser, T_IDENTIFICATOR) != 0 || expect(parser, T_COLON) != 0 || parse_type(parser, &type) != 0) {
        node_free(param);
        return 2;
    }

    node_add(param, type);
    node_add(params, param);

    return parse_next_params(parser, params);
}

// +-----------------------------------------------------------------+
// | @brief Spracuje zoznam parametrov funkcie a vrati jeho AST uzol
// +-----------------------------------------------------------------+
int parse_params(Parser *parser, Node **out) {
    *out = NULL;
    Node *params = node_new(NODE_PARAMS, NULL);

    if (check(parser, T_RIGHT_BRACKET)) {
        *out = params;
        return 0;
    }

    Node *param = node_new(NODE_PARAM, parser->token_attribute.str);
    Node *type = NULL;

    if (expect(parser, T_IDENTIFICATOR) != 0 || expect(parser, T_COLON) != 0 || parse_type(parser, &type) != 0) {
        node_free(param);
        node_free(params);
        return 2;
    }

    node_add(param, type);
    node_add(params, param);

    int result = parse_next_params(parser, params);
    if (result != 0) {
        node_free(params);
        return result;
    }

    *out = params;
    return 0;
}
// +----------------------------------------------------------------------------------------------+
// | @brief Prida pocet prvkov dalsieho zoznamu do tvaru zoznamov (PARAMLISTS), napr. "1,1,1"
// | node = uzol NODE_PARAMS alebo NODE_ARGS, tvar je ulozeny v jeho value
// | "" = ziadny zoznam, "0" = jeden prazdny zoznam, "0,1" = prazdny zoznam a zoznam s jednym prvkom
// +----------------------------------------------------------------------------------------------+
static int append_list_size(Node *node, size_t size) {
    size_t length = node->value != NULL ? strlen(node->value) : 0;
    char number[32];
    int written = snprintf(number, sizeof number, "%s%zu", length > 0 ? "," : "", size);

    if (written < 0 || (size_t)written >= sizeof number)
        return 99;

    char *value = realloc(node->value, length + (size_t)written + 1);
    if (value == NULL)
        return 99;

    memcpy(value + length, number, (size_t)written + 1);
    node->value = value;
    return 0;
}

// +-----------------------------------------------------------------------------+
// | @brief Presunie potomkov jedneho zoznamu do spolocneho uzla a uvolni zoznam
// | potomkovia ostavaju v rovnakom poradi, do target sa prida aj velkost zoznamu
// +-----------------------------------------------------------------------------+
static int merge_list(Node *target, Node *list) {
    for (size_t i = 0; i < list->count; i++)
        node_add(target, list->children[i]);

    int result = append_list_size(target, list->count);
    list->count = 0;
    node_free(list);
    return result;
}

// +----------------------------------------------------------------------------------------+
// | @brief Spracuje nula alebo viac zoznamov parametrov za menom funkcie (PARAMLISTS)
// | vsetky parametre su v jednom uzle NODE_PARAMS, rozdelenie na zoznamy je v jeho value
// +----------------------------------------------------------------------------------------+
int parse_param_lists(Parser *parser, Node **out) {
    *out = NULL;
    Node *params = node_new(NODE_PARAMS, "");

    while (match(parser, T_LEFT_BRACKET)) {
        Node *list = NULL;

        if (parse_params(parser, &list) != 0 || expect(parser, T_RIGHT_BRACKET) != 0) {
            node_free(list);
            node_free(params);
            return 2;
        }

        if (merge_list(params, list) != 0) {
            node_free(params);
            return 99;
        }
    }

    *out = params;
    return 0;
}

// +-----------------------------------------------------------------+
// | @brief Spracuje argumenty volania funkcie a vrati jeho AST uzol
// +-----------------------------------------------------------------+
int parse_args(Parser *parser, Node **out) {
    *out = NULL;
    Node *args = node_new(NODE_ARGS, NULL);

    if (check(parser, T_RIGHT_BRACKET)) {
        *out = args;
        return 0;
    }
//parsuje argumenty po ciarke prida uz hotovy argument do args a ide dalej na dalsi argument
    while (true) {
        Node *argument = NULL;
        int result = parse_expression(parser, &argument);
        if (result != 0) {
            node_free(argument);
            node_free(args);
            return result;
        }

        node_add(args, argument);

        if (!match(parser, T_COMMA))
            break;

        if (check(parser, T_RIGHT_BRACKET)) {
            node_free(args);
            return syntax_error(parser, "vyraz po ciarke");
        }
    }

    *out = args;
    return 0;
}

// +------------------------------------------------------------------------------------+
// | @brief Dokonci parsovanie volania funkcie po tom co bol nacitany jej identifikator
// | call = uz vytvoreny uzol NODE_FUNCALL s menom funkcie (funkcia ho prebera)
// | dalsie zoznamy argumentov (PARAMLISTS) musia nasledovat na tom istom riadku, napr. add(1)(2)
// +------------------------------------------------------------------------------------+
int parse_funcall_after_identifier(Parser *parser, Node *call, Node **out) {
    *out = NULL;
    Node *args = node_new(NODE_ARGS, "");
    node_add(call, args);

    do {
        Node *list = NULL;

        if (expect(parser, T_LEFT_BRACKET) != 0 || parse_args(parser, &list) != 0 ||
            expect(parser, T_RIGHT_BRACKET) != 0) {
            node_free(list);
            node_free(call);
            return 2;
        }

        if (merge_list(args, list) != 0) {
            node_free(call);
            return 99;
        }
    } while (check(parser, T_LEFT_BRACKET) && !parser->scanner->token.newline_before);

    *out = call;
    return 0;
}

// +--------------------------------------------------------------------+
// | @brief Parsuje volanie funkcie ked je aktualny token identifikator
// +--------------------------------------------------------------------+
int parse_funcall(Parser *parser, Node **out) {
    *out = NULL;
    Node *call = node_new(NODE_FUNCALL, parser->token_attribute.str);

    if (expect(parser, T_IDENTIFICATOR) != 0) {
        node_free(call);
        return 2;
    }

    return parse_funcall_after_identifier(parser, call, out);
}

// +--------------------------------------+
// | @brief Spracuje deklaraciu premennej
// +--------------------------------------+
int parse_var(Parser *parser, Node **out) {
    *out = NULL;

    if (expect(parser, KW_VAR) != 0)
        return 2;

    Node *var = node_new(NODE_VAR, parser->token_attribute.str);
    Node *type = NULL;
    Node *expr = NULL;

    if (expect(parser, T_IDENTIFICATOR) != 0) {
        node_free(var);
        return 2;
    }

    if (match(parser, T_COLON) && parse_type(parser, &type) != 0) {
        node_free(var);
        return 2;
    }

    if (type == NULL)
        type = node_new(NODE_TYPE, NULL); // typ neuvedeny
    node_add(var, type);

    if (expect(parser, T_EQUAL) != 0) {
        node_free(var);
        return 2;
    }

    int result = parse_expression(parser, &expr);
    if (result != 0) {
        node_free(var);
        return result;
    }

    node_add(var, expr);
    *out = var;
    return 0;
}

// +-----------------------------------------------+
// | @brief Spracuje deklaraciu nemennej premennej
// +-----------------------------------------------+
int parse_val(Parser *parser, Node **out) {
    *out = NULL;

    if (expect(parser, KW_VAL) != 0)
        return 2;

    Node *val = node_new(NODE_VAL, parser->token_attribute.str);
    Node *type = NULL;
    Node *expr = NULL;

    if (expect(parser, T_IDENTIFICATOR) != 0) {
        node_free(val);
        return 2;
    }

    if (match(parser, T_COLON) && parse_type(parser, &type) != 0) {
        node_free(val);
        return 2;
    }

    if (type == NULL)
        type = node_new(NODE_TYPE, NULL); // typ neuvedeny
    node_add(val, type);

    if (expect(parser, T_EQUAL) != 0) {
        node_free(val);
        return 2;
    }

    int result = parse_expression(parser, &expr);
    if (result != 0) {
        node_free(val);
        return result;
    }

    node_add(val, expr);
    *out = val;
    return 0;
}

// +-------------------------------------------------------------------------------------------+
// | @brief Dokonci parsovanie priradenia po tom, co bol identifikator rozpoznany ako premenna
// | assign = uz vytvoreny uzol NODE_ASSIGN s menom premennej (funkcia ho prebera)
// +-------------------------------------------------------------------------------------------+
int parse_assign_after_identifier(Parser *parser, Node *assign, Node **out) {
    *out = NULL;

    if (expect(parser, T_EQUAL) != 0) {
        node_free(assign);
        return 2;
    }

    Node *expr = NULL;
    int result = parse_expression(parser, &expr);
    if (result != 0) {
        node_free(assign);
        return result;
    }

    node_add(assign, expr);
    *out = assign;
    return 0;
}

// +----------------------------------------------------+
// | @brief Spracuje podmienku pre obe vetvy prikazu if
// +----------------------------------------------------+
int parse_if(Parser *parser, Node **out) {
    *out = NULL;
    Node *cond = NULL;
    Node *then_block = NULL;
    Node *else_block = NULL;
    size_t if_indent = parser->scanner->token.indent; // odsadenie riadku s if, else musi byt zarovnane s nim

    if (expect(parser, KW_IF) != 0 || parse_expression(parser, &cond) != 0 || expect(parser, KW_THEN) != 0 ||
        expect(parser, T_EOL) != 0 || parse_block(parser, &then_block) != 0) {
        node_free(cond);
        node_free(then_block);
        return 2;
    }

    int result = 0;
    bool has_else = check(parser, KW_ELSE) && parser->scanner->token.starts_line &&
                    parser->scanner->token.indent == if_indent;

    if (!has_else) {
        // BOOLTHEN -> chybajuce else sa sprava ako vetva s ()
        else_block = node_new(NODE_BLOCK, NULL);
        node_add(else_block, node_new(NODE_UNIT, NULL));
    } else {
        consume(parser);

        if (check(parser, KW_IF)) { // BOOLTHEN -> else if
            Node *nested = NULL;
            result = parse_if(parser, &nested);
            if (result == 0) {
                else_block = node_new(NODE_BLOCK, NULL);
                node_add(else_block, nested);
            }
        } else if (expect(parser, T_EOL) != 0) {
            result = 2;
        } else {
            result = parse_block(parser, &else_block);
        }
    }

    if (result != 0) {
        node_free(cond);
        node_free(then_block);
        return result;
    }

    Node *node = node_new(NODE_IF, NULL);
    node_add(node, cond);
    node_add(node, then_block);
    node_add(node, else_block);
    *out = node;
    return 0;
}

// +------------------------------+
// | @brief Spracuje cyklus while
// +------------------------------+
int parse_while(Parser *parser, Node **out) {
    *out = NULL;
    Node *cond = NULL;
    Node *body = NULL;

    if (expect(parser, KW_WHILE) != 0 || parse_expression(parser, &cond) != 0 || expect(parser, KW_DO) != 0 ||
        expect(parser, T_EOL) != 0) {
        node_free(cond);
        return 2;
    }

    int result = parse_block(parser, &body);
    if (result != 0) {
        node_free(cond);
        return result;
    }

    Node *node = node_new(NODE_WHILE, NULL);
    node_add(node, cond);
    node_add(node, body);
    *out = node;
    return 0;
}

// +-------------------------------+
// | @brief Spracuje prikaz return
// +-------------------------------+
int parse_return(Parser *parser, Node **out) {
    *out = NULL;

    if (expect(parser, KW_RETURN) != 0)
        return 2;

    Node *ret = node_new(NODE_RETURN, NULL);

    if (check(parser, T_EOL)) {
        *out = ret;
        return 0;
    }

    Node *expr = NULL;
    int result = parse_expression(parser, &expr);
    if (result != 0) {
        node_free(ret);
        return result;
    }

    node_add(ret, expr);
    *out = ret;
    return 0;
}

// +-------------------------------------------------------------------------------------------+
// | @brief Rozhodne podla aktualneho tokenu aky prikaz ma spracovat a vrati vysledny AST uzol
// +-------------------------------------------------------------------------------------------+
int parse_statement(Parser *parser, Node **out) {
    *out = NULL;

    switch (parser->current_token) {
    case KW_VAR:
        return parse_var(parser, out);
    case KW_VAL:
        return parse_val(parser, out);
    case KW_RETURN:
        return parse_return(parser, out);
    case KW_IF:
        return parse_if(parser, out);
    case KW_WHILE:
        return parse_while(parser, out);
    case T_IDENTIFICATOR: {
        // meno si treba ulozit pred consume, typ uzla sa doplni nizsie
        Node *stmt = node_new(NODE_IDENTIFIER, parser->token_attribute.str);
        consume(parser);

        if (check(parser, T_EQUAL)) {
            stmt->type = NODE_ASSIGN;
            return parse_assign_after_identifier(parser, stmt, out);
        }

        if (check(parser, T_LEFT_BRACKET)) {
            stmt->type = NODE_FUNCALL;
            return parse_funcall_after_identifier(parser, stmt, out);
        }

        if (parser->scanner->token.indent == 0) {
            node_free(stmt);
            syntax_error(parser, "neocakavany token");
            return 2;
        }
        *out = stmt;
        return 0;
    }

    default: {
        parser->allow_unit_expression = true;
        int result = parse_expression(parser, out);
        parser->allow_unit_expression = false;
        return result;
    }
    }
}

// +---------------------------------------------------------------------------------------------------------+
// | @brief Pokusi sa najst dalsi prikaz v bloku. Ak uspeje, prida jeho uzol do block a rekurzivne pokracuje
// +---------------------------------------------------------------------------------------------------------+
int parse_next_statement(Parser *parser, Node *block, size_t block_indent) {
    bool had_newline = match(parser, T_EOL);
    while (match(parser, T_EOL)) {
    }

    if (parser->scanner->token.starts_line && parser->scanner->token.indent < block_indent)
        return 0;

    if (!had_newline && (!parser->scanner->token.starts_line || parser->scanner->token.indent != block_indent))
        return 0;

    if (check(parser, T_EOF) || check(parser, KW_ELSE))
        return 0;

    if (parser->scanner->token.indent == 0 && (check(parser, KW_DEF) || check(parser, T_MAIN_ANNOTATION)))
        return 0;

    Node *stmt = NULL;
    if (parse_statement(parser, &stmt) != 0)
        return 2;
    node_add(block, stmt);

    return parse_next_statement(parser, block, block_indent);
}

// +----------------------------------------------------+
// | @brief Vytvori blok prikazov a vrati jeho AST uzol
// +----------------------------------------------------+
int parse_block(Parser *parser, Node **out) {
    *out = NULL;

    if (check(parser, T_EOL) || check(parser, T_EOF) || check(parser, KW_ELSE))
        return 2;

    Node *block = node_new(NODE_BLOCK, NULL);
    Node *stmt = NULL;
    size_t block_indent = parser->scanner->token.indent;

    if (parse_statement(parser, &stmt) != 0) {
        node_free(block);
        return 2;
    }

    node_add(block, stmt);

    int result = parse_next_statement(parser, block, block_indent);
    if (result != 0) {
        node_free(block);
        return result;
    }

    *out = block;
    return 0;
}

// +------------------------------------+
// |  @brief Spracuje definiciu funkcie
// +------------------------------------+
int parse_fundef(Parser *parser, Node **out) {
    *out = NULL;

    if (expect(parser, KW_DEF) != 0)
        return 2;

    Node *fn = node_new(NODE_FUNDEF, parser->token_attribute.str);
    Node *params = NULL;
    Node *type = NULL;
    Node *body = NULL;

    if (expect(parser, T_IDENTIFICATOR) != 0 || parse_param_lists(parser, &params) != 0 ||
        expect(parser, T_COLON) != 0 || parse_type(parser, &type) != 0 || expect(parser, T_EQUAL) != 0) {
        node_free(params);
        node_free(type);
        node_free(fn);
        return 2;
    }

    node_add(fn, params);
    node_add(fn, type);

    int result;
    if (match(parser, T_EOL))
        result = parse_block(parser, &body);
    else {
        parser->allow_unit_expression = true;
        result = parse_expression(parser, &body);
        parser->allow_unit_expression = false;
    }

    if (result != 0) {
        node_free(fn);
        return result;
    }

    node_add(fn, body);
    *out = fn;
    return 0;
}

// +-------------------------------------------+
// | @brief Spracuje definiciu hlavnej funkcie
// +-------------------------------------------+
int parse_mainfun(Parser *parser, Node **out) {
    *out = NULL;

    if (!match(parser, T_MAIN_ANNOTATION) && (expect(parser, T_SIGN) != 0 || expect(parser, KW_MAIN) != 0))
        return 2;

    while (match(parser, T_EOL)) {
    }

    if (expect(parser, KW_DEF) != 0)
        return 2;

    Node *main_fn = node_new(NODE_MAIN, parser->token_attribute.str);
    Node *type = NULL;
    Node *body = NULL;

    if (expect(parser, T_IDENTIFICATOR) != 0 || expect(parser, T_LEFT_BRACKET) != 0 ||
        expect(parser, T_RIGHT_BRACKET) != 0 || expect(parser, T_COLON) != 0 || parse_type(parser, &type) != 0 ||
        expect(parser, T_EQUAL) != 0 || expect(parser, T_EOL) != 0) {
        node_free(type);
        node_free(main_fn);
        return 2;
    }

    node_add(main_fn, type);

    int result = parse_block(parser, &body);
    if (result != 0) {
        node_free(main_fn);
        return result;
    }

    node_add(main_fn, body);
    *out = main_fn;
    return 0;
}

// +---------------------------------------------------------------------------------------------------------+
// | @brief Spracuje cely program, pri uspechu ulozi koren AST do parser->ast, pri chybe je parser->ast NULL
// +---------------------------------------------------------------------------------------------------------+
int parse_program(Parser *parser) {
    int result = 0;
    Node *program = node_new(NODE_PROGRAM, NULL);
    Node *child = NULL;

    parser->ast = NULL;

    if (parse_prolog(parser) != 0) {
        result = 2;
        goto done;
    }

    while (check(parser, KW_DEF)) {
        if (parse_fundef(parser, &child) != 0) {
            result = 2;
            goto done;
        }
        node_add(program, child);

        while (match(parser, T_EOL)) {
        }
    }

    if (parse_mainfun(parser, &child) != 0) {
        result = 2;
        goto done;
    }
    node_add(program, child);

    while (match(parser, T_EOL)) {
    }

    while (check(parser, KW_DEF)) {
        if (parse_fundef(parser, &child) != 0) {
            result = 2;
            goto done;
        }
        node_add(program, child);
        while (match(parser, T_EOL)) {
        }
    }

    result = check(parser, T_EOF) ? 0 : 2;

done:
    result = parser->error_code == 1 ? 1 : result;

    if (result == 0)
        parser->ast = program;
    else
        node_free(program);

    return result;
}
