/*-------------------------------------------*
 | @brief Hlavny subor pre analyzu vyrazov
 | @date 1. 11. 2026
 | @authors Tym xplaskj00
 *-------------------------------------------*/

#include "expressions.h"
#include "errors.h"

#include <stdlib.h>

enum {
    UNARY_MINUS,
    MULTIPLY,
    DIVIDE,
    PLUS,
    MINUS,
    LESS,
    LESS_EQUAL,
    GREATER,
    GREATER_EQUAL,
    EQUAL,
    NOT_EQUAL,
    LEFT_PAREN,
    RIGHT_PAREN,
    END,
    OPERAND,
    SIZE
};
typedef enum {
    S, // < SHIFT
    R, // > REDUCE
    E, // = EQUAL
    F  // ERROR
} PrecedenceAction;

static const PrecedenceAction precedence_table[SIZE][SIZE] = {/*          u- *  /  +  -  <  <= >  >= == != (  )  $  i */
                                                              /* "u-" */ {S, R, R, R, R, R, R, R, R, R, R, S, R, R, S},
                                                              /* "*"  */ {S, R, R, R, R, R, R, R, R, R, R, S, R, R, S},
                                                              /* "/"  */ {S, R, R, R, R, R, R, R, R, R, R, S, R, R, S},
                                                              /* "+"  */ {S, S, S, R, R, R, R, R, R, R, R, S, R, R, S},
                                                              /* "-"  */ {S, S, S, R, R, R, R, R, R, R, R, S, R, R, S},
                                                              /* "<"  */ {S, S, S, S, S, F, F, F, F, F, F, S, R, R, S},
                                                              /* "<=" */ {S, S, S, S, S, F, F, F, F, F, F, S, R, R, S},
                                                              /* ">"  */ {S, S, S, S, S, F, F, F, F, F, F, S, R, R, S},
                                                              /* ">=" */ {S, S, S, S, S, F, F, F, F, F, F, S, R, R, S},
                                                              /* "==" */ {S, S, S, S, S, F, F, F, F, F, F, S, R, R, S},
                                                              /* "!=" */ {S, S, S, S, S, F, F, F, F, F, F, S, R, R, S},
                                                              /* "("  */ {S, S, S, S, S, F, S, S, S, S, S, S, E, F, S},
                                                              /* ")"  */ {F, R, R, R, R, R, R, R, R, R, R, F, R, R, F},
                                                              /* "$"  */ {S, S, S, S, S, S, S, S, S, S, S, S, F, F, S},
                                                              /* "i"  */ {R, R, R, R, R, R, R, R, R, R, R, F, R, R, F}};

typedef struct {
    bool is_expression;
    int terminal;
    Node *node; // uzol AST (operand alebo zredukovany vyraz), inak NULL
} StackItem;

typedef struct {
    StackItem *items;
    size_t length;
    size_t capacity;
} PrecedenceStack;

static StackItem terminal_item(int terminal) { // vytvara terminal
    return (StackItem){.is_expression = false, .terminal = terminal, .node = NULL};
}

static StackItem expression_item(Node *node) { // vytvara neterminal
    return (StackItem){.is_expression = true, .terminal = -1, .node = node};
}

static const char *op_text(int terminal) { // text operatora pre uzol NODE_BINOP
    switch (terminal) {
    case MULTIPLY:
        return "*";
    case DIVIDE:
        return "/";
    case PLUS:
        return "+";
    case MINUS:
        return "-";
    case LESS:
        return "<";
    case LESS_EQUAL:
        return "<=";
    case GREATER:
        return ">";
    case GREATER_EQUAL:
        return ">=";
    case EQUAL:
        return "==";
    case NOT_EQUAL:
        return "!=";
    default:
        return NULL;
    }
}

Node *operand_node(const Parser *parser) { // list AST z aktualneho tokenu (pred consume)
    int type;

    switch (parser->current_token) {
    case T_NUMBER:
    case T_ZERO:
        type = NODE_INT;
        break;
    case T_DOUBLE:
        type = NODE_DOUBLE;
        break;
    case T_STRING:
    case T_LONG_STRING:
        type = NODE_STRING;
        break;
    default:
        type = NODE_IDENTIFIER;
        break;
    }

    return node_new(type, parser->token_attribute.str);
}
static bool stack_push(PrecedenceStack *stack, StackItem item) {
    if (stack->length == stack->capacity) {
        size_t new_capacity = stack->capacity; // kontrola dlzky pola a nastavenie dlzky
        if (new_capacity == 0) {
            new_capacity = 64;
        } else {
            new_capacity += 64;
        }
        if (new_capacity < stack->capacity) // kontrola pretecenia alokovanej pamate
        {
            return false;
        }
        StackItem *new_items = realloc(stack->items, new_capacity * sizeof(*new_items));
        if (new_items == NULL) {

            return false;
        }
        stack->items = new_items;
        stack->capacity = new_capacity;
    }
    stack->items[stack->length++] = item; // ulozenie itemu a zvysenie dlzky
    return true;
}

static int top_terminal(const PrecedenceStack *stack) {
    for (size_t i = stack->length; i > 0; i--) {
        if (!stack->items[i - 1].is_expression) { // ak item nie je neterminal
            return stack->items[i - 1].terminal;
        }
    }
    return -1;
}
static bool stack_has_open_parenthesis(const PrecedenceStack *stack) {
    size_t depth = 0;

    for (size_t i = 0; i < stack->length; i++) {
        if (stack->items[i].is_expression)
            continue;
        if (stack->items[i].terminal == LEFT_PAREN)
            depth++;
        if (stack->items[i].terminal == RIGHT_PAREN && depth > 0)
            depth--;
    }

    return depth > 0; // kontroluje ci su vsetky zatvorky uzavrete
}
static bool map_input_token(Token token, bool expects_operand, int *terminal,
                            bool *is_end) { //prelozi operand zo scanneru na kategoriu z precedencnej tabulky
    *is_end = false;

    switch (token) {
    case T_MINUS:
        *terminal = expects_operand ? UNARY_MINUS : MINUS;
        return true;
    case T_MULTIPLY:
        *terminal = MULTIPLY;
        return true;
    case T_DIVIDE:
        *terminal = DIVIDE;
        return true;
    case T_PLUS:
        *terminal = PLUS;
        return true;
    case T_LEFT_BEAK:
        *terminal = LESS;
        return true;
    case T_LEFT_BEAK_EQUAL:
        *terminal = LESS_EQUAL;
        return true;
    case T_RIGHT_BEAK:
        *terminal = GREATER;
        return true;
    case T_RIGHT_BEAK_EQUAL:
        *terminal = GREATER_EQUAL;
        return true;
    case T_DOUBLE_EQUAL:
        *terminal = EQUAL;
        return true;
    case T_NOT_EQUAL:
        *terminal = NOT_EQUAL;
        return true;
    case T_LEFT_BRACKET:
        *terminal = LEFT_PAREN;
        return true;
    case T_RIGHT_BRACKET:
        *terminal = RIGHT_PAREN;
        return true;
    case T_NUMBER:
    case T_ZERO:
    case T_DOUBLE:
    case T_STRING:
    case T_LONG_STRING:
    case T_IDENTIFICATOR:
        *terminal = OPERAND;
        return true;
    case T_EOL:
    case T_EOF:
    case T_SEMICOLON:
    case T_COMMA: //sluzi ako hranica medzi argumentami pre funexp
    case KW_THEN:
    case KW_DO:
        *terminal = END;
        *is_end = true;
        return true;
    default:
        return false;
    }
}
static bool reduce_stack(PrecedenceStack *stack) { // pravidla redukovania
    size_t n = stack->length;
    if (n <= 1)
        return false;

    StackItem *items = stack->items;

    // Operand: i -> E
    if (!items[n - 1].is_expression && items[n - 1].terminal == OPERAND) { // ak vrch stacku nie je E a je to terminal
        items[n - 1] = expression_item(items[n - 1].node);                 // nahradi za E, uzol operandu ostava
        return true;
    }
    // zatvorkovy vyraz (E) -> E
    if (!items[n - 1].is_expression &&
        items[n - 1].terminal == RIGHT_PAREN) {      // ak nie je vrch netermnal a je to prava zatvorka
        if (n >= 3 && !items[n - 3].is_expression && // kontrola n=3 lebo ( E )
            items[n - 3].terminal == LEFT_PAREN && items[n - 2].is_expression) {
            Node *inner = items[n - 2].node; // zatvorky uzol nevytvaraju
            stack->length -= 3;
            return stack_push(stack, expression_item(inner)); // zmensi zasobnik o tri a vraca neterminal zredukovany
        }

        if (n >= 2 && !items[n - 2].is_expression && // ak su prazdne zatvorky ( )
            items[n - 2].terminal == LEFT_PAREN) {

            return false;
        }

        return false;
    }

    if (!items[n - 1].is_expression) {
        return false;
    } // ak prve nieje neterminal

    // unarne minus E -> E
    if (n >= 2 && !items[n - 2].is_expression &&
        items[n - 2].terminal == UNARY_MINUS) { // ak druhe nieje neterminal ale je tam unarne minus za E
        Node *unary = node_new(NODE_UNARY_MINUS, NULL);
        node_add(unary, items[n - 1].node);
        stack->length -= 2;
        return stack_push(stack, expression_item(unary));
    }

    // redukcia dvoch neterminalov na jeden E * E -> E
    if (n >= 3 && items[n - 1].is_expression && !items[n - 2].is_expression && items[n - 3].is_expression &&
        (items[n - 2].terminal == MULTIPLY || items[n - 2].terminal == DIVIDE || items[n - 2].terminal == PLUS ||
         items[n - 2].terminal == MINUS || items[n - 2].terminal == LESS || items[n - 2].terminal == LESS_EQUAL ||
         items[n - 2].terminal == GREATER || items[n - 2].terminal == GREATER_EQUAL || items[n - 2].terminal == EQUAL ||
         items[n - 2].terminal == NOT_EQUAL)) {
        Node *binop = node_new(NODE_BINOP, op_text(items[n - 2].terminal));
        node_add(binop, items[n - 3].node);
        node_add(binop, items[n - 1].node);
        stack->length -= 3;
        return stack_push(stack, expression_item(binop));
    }

    return false;
}
static bool expression_is_complete(const PrecedenceStack *stack) { // overenie ci je na stack samotne E
    return stack->length == 2 &&                                   // dlzka dva lebo prvy znak je vzdy dolla sign
           !stack->items[0].is_expression && stack->items[0].terminal == END && stack->items[1].is_expression;
}

static const char *value_member_function(const char *member) { //prelozenie operacie 
    if (strcmp(member, "toString") == 0) {
        return "toStr";
    }
    if (strcmp(member, "toInt") == 0) {
        return "$valmem_toInt";
    }
    if (strcmp(member, "floor") == 0) {
        return "$valmem_floor";
    }
    if (strcmp(member, "length") == 0) {
        return "strLength";
    }
    return NULL;
}

static bool parse_value_member(Parser *parser, PrecedenceStack *stack) {
    if (parser->current_token != T_DOT) {
        return false;
    }
    if (stack->length <= 1) {
        syntax_error(parser, " ocakavame hodnotu pred bodkou");
        return false;
    }

    //
    int terminal = top_terminal(stack); //kontrola vrchu a redukcia 
    while (terminal == OPERAND || terminal == RIGHT_PAREN || terminal == UNARY_MINUS) {
        if (!reduce_stack(stack)) {
            syntax_error(parser, "ocakavame hodnotu pred bodkou");
            return false;
        }
        terminal = top_terminal(stack);
    }

    consume(parser); // overenie ci ide po bodke valmem funkcia
    if (!check(parser, T_IDENTIFICATOR)) {
        syntax_error(parser, "nazov clena po bodke");
        return false;
    }

    const char *function_name = value_member_function(parser->token_attribute.str); //kontrola ci mame 4 operacie ktore su podporovane  
    if (function_name == NULL) {
        syntax_error(parser, "toString, toInt, floor alebo length");
        return false;
    }
    //napr text.length
    Node *receiver = stack->items[stack->length - 1].node; //ukazuje na uzol text
    Node *args = node_new(NODE_ARGS, NULL); //vytvori miesto v zozname argumentov pre text
    Node *call = node_new(NODE_FUNCALL, function_name); //vytvori miesto pre length
    node_add(args, receiver);
    node_add(call, args);
    stack->items[stack->length - 1].node = call; //nahradi text uzol s strlength(text)

    consume(parser); //spapa mnam mnam length
    return true;
}

int parse_expression(Parser *parser, Node **out) { // telo parsera
    PrecedenceStack stack = {0};
    bool expects_operand = true; // kvoli unarnemu minus
    size_t expression_indent = parser->scanner->token.indent;
    int result = 2; // syntakticka chyba keby sa nepodarilo
    bool syntax_error_reported = false;
    *out = NULL;

    if (!stack_push(&stack, terminal_item(END))) { // vkladanie $ na zaciatok stacku ak nepodari tak chyba 99
        free(stack.items);
        return 99;
    }

    while (true) {
        if (check(parser, T_RIGHT_BRACKET) && !stack_has_open_parenthesis(&stack) &&
            expression_is_complete(&stack)) { //podmienka aby nespapal )
            result = 0;
            break;
        }

        if (check(parser, T_DOT)) {
            if (expects_operand) {
                break;
            }
            if (!parse_value_member(parser, &stack)) {
                syntax_error_reported = true;
                break;
            }
            continue;
        }

        if (check(parser, T_EOL) &&
            stack_has_open_parenthesis(&stack)) { // kontrola konca riadku a neuzavretej zatvorky
            consume(parser);
            if (parser->scanner->token.indent <= expression_indent)
                break;
            continue; // ak ano spapa (mnam mnam) koniec riadka a ide dalej
        }

        int input_terminal; // kategoria precedencnej tabulky
        bool is_end;
        if (!map_input_token(parser->current_token, expects_operand, &input_terminal,
                             &is_end)) { // ak nevie prelozit ak. scanner na kategoriu prec. tab tak sa rozbije :(
            break;
        }

        if (is_end &&
            expression_is_complete(
                &stack)) { // ak vstup je koniec a obsahuje jeden krasny neterminal tak sa zasa rozbije ale uz s 0 :)
            result = 0;
            break;
        }

        int stack_terminal = top_terminal(&stack); // hlada najvysii terminal
        if (stack_terminal < 0 || stack_terminal >= SIZE)
            break; // kontrola indexu terminalu

        PrecedenceAction action = precedence_table[stack_terminal][input_terminal];
        // implementacia akcii
        if (action == S) {
            if (input_terminal == OPERAND) {
                StackItem operand = terminal_item(OPERAND);
                if (parser->current_token == T_IDENTIFICATOR) {
                    operand.node = operand_node(parser);
                    consume(parser);
                    if (check(parser, T_LEFT_BRACKET)) {
                        Node *call = node_new(NODE_FUNCALL, operand.node->value);
                        node_free(operand.node);
                        operand.node = NULL;
                        if (parse_funcall_after_identifier(parser, call, &operand.node) != 0) {
                            break;
                        }
                    }
                } else {
                    operand.node = operand_node(parser); // hodnotu treba zobrat pred consume
                    consume(parser);
                }
                if (!stack_push(&stack,
                                operand)) { // ak mame vstupe operand vlozime ho ako i na stack a ocakavame operator
                    node_free(operand.node);
                    break;
                }
                expects_operand = false;
            } else {
                if (input_terminal == END || !stack_push(&stack, terminal_item(input_terminal)))
                    break;
                expects_operand = input_terminal != RIGHT_PAREN;
            }
            if (input_terminal != OPERAND)
                consume(parser); // nacita dalsi token
        } else if (action == E) {
            if (input_terminal == RIGHT_PAREN && stack.length >= 2 && !stack.items[stack.length - 1].is_expression &&
                stack.items[stack.length - 1].terminal == LEFT_PAREN) {
                if (!parser->allow_unit_expression)
                    break;
                stack.length--;
                if (!stack_push(&stack, expression_item(node_new(NODE_UNIT, NULL))))
                    break;
                expects_operand = false;
                consume(parser);
                continue;
            }
            if (input_terminal != RIGHT_PAREN || !stack_push(&stack, terminal_item(RIGHT_PAREN)))
                break; // ocakava uzatvaraciu zatvorku
            expects_operand = false;
            consume(parser);
        } else if (action == R) { // redukuje E * E na E
            if (!reduce_stack(&stack))
                break;
        } else {
            break;
        }
    }

    if (result == 0) {
        *out = stack.items[1].node; // vysledny strom vyrazu
        stack.items[1].node = NULL;
    }
    for (size_t i = 0; i < stack.length; i++)
        node_free(stack.items[i].node); // pri chybe uvolni rozpracovane uzly

    free(stack.items);

    if (result == 2 && !syntax_error_reported)
        syntax_error(parser, "divine intellect");

    return result;
}
