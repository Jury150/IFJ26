
#include "expressions.h"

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

static const PrecedenceAction precedence_table [SIZE][SIZE] = {
    /*          u- *  /  +  -  <  <= >  >= == != (  )  $  i */
    /* "u-" */ {S, R, R, R, R, R, R, R, R, R, R, S, R, R, S},
    /* "*" */  {S, R, R, R, R, R, R, R, R, R, R, S, R, R, S},
    /* "/" */  {S, R, R, R, R, R, R, R, R, R, R, S, R, R, S},
    /* "+" */  {S, S, S, R, R, R, R, R, R, R, R, S, R, R, S},
    /* "-" */  {S, S, S, R, R, R, R, R, R, R, R, S, R, R, S},
    /* "<" */  {S, S, S, S, S, F, F, F, F, F, F, S, R, R, S},
    /* "<=" */ {S, S, S, S, S, F, F, F, F, F, F, S, R, R, S},
    /* ">" */  {S, S, S, S, S, F, F, F, F, F, F, S, R, R, S},
    /* "=>" */ {S, S, S, S, S, F, F, F, F, F, F, S, R, R, S},
    /* "==" */ {S, S, S, S, S, F, F, F, F, F, F, S, R, R, R},
    /* "!=" */ {S, S, S, S, S, F, F, F, F, F, F, S, R, R, S},
    /* "(" */  {S, S, S, S, S, F, S, S, S, S, S, S, E, F, S},
    /* ")" */  {F, R, R, R, R, R, R, R, R, R, R, F, R, R, F},
    /* "$" */  {S, S, S, S, S, F, S, S, S, S, S, S, F, F, S},
    /* "i" */  {R, R, R, R, R, R, R, R, R, R, R, F, R, R, F}
};

typedef struct 
{
    bool is_expression;
    int terminal;
} StackItem;

typedef struct {
    StackItem *items;
    size_t length;
    size_t capacity;
}PrecedenceStack;

static StackItem terminal_item(int terminal) { //vytvara  terminal
    return (StackItem){.is_expression = false, .terminal = terminal};
}

static StackItem expression_item(void) { //vytvara neterminal 
    return (StackItem){.is_expression = true, .terminal = -1};
}
static bool stack_push(PrecedenceStack *stack, StackItem item) {
    if (stack->length == stack->capacity) {
        size_t new_capacity = stack->capacity;//kontrola dlzky pola a nastavenie dlzky
        if (new_capacity == 0 ){
          new_capacity =64;
        }
            else
            {
                size_t new_capacity = new_capacity + 64;
            }
        if (new_capacity < stack->capacity) //kontorla pretecenia alokovanej pamate
        {
            return false;
        }
        StackItem *new_items = realloc(stack->items, new_capacity * sizeof(*new_items));
        if (new_items == NULL){

         return false;
        }
        stack->items = new_items;
        stack->capacity = new_capacity;
    }
    stack->items[stack->length++] = item; //ulozenie itemu a zvysenie dlzky
    return true;
}

static int top_terminal(const PrecedenceStack *stack) { 
    for (size_t i = stack->length; i > 0; i--) {
        if (!stack->items[i - 1].is_expression) //ak item nie je neterminal
        {
         return stack->items[i - 1].terminal;
        }
    }
    return -1;
}
static bool stack_has_open_parenthesis(const PrecedenceStack *stack) {
    size_t depth = 0;

    for (size_t i = 0; i < stack->length; i++) {
        if (stack->items[i].is_expression) continue;
        if (stack->items[i].terminal == LEFT_PAREN) depth++;
        if (stack->items[i].terminal == RIGHT_PAREN && depth > 0) depth--;
    }

    return depth > 0; //kontroluje ci su vsetky zatvorky uzavrete
}
