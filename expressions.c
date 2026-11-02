#define PSA_SIZE 15

typedef enum {
    S, // < SHIFT
    R, // > REDUCE
    E, // = EQUAL
    F // ERROR
} Sign;

int precedence_table[PSA_SIZE][PSA_SIZE] = {
    /*          u- *  /  +  -  <  <= >  => == != (  )  $  i */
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


