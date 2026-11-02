#define PSA_SIZE 15

typedef enum {
    L, // <
    R, // >
    E, // =
    F // forbidden
} Sign;

int precedence_table[PSA_SIZE][PSA_SIZE] = {
    /*          u- *  /  +  -  <  <= >  => == != (  )  $  i */
    /* "u-" */ {L, R, R, R, R, R, R, R, R, R, R, L, R, R, L},
    /* "*" */  {L, R, R, R, R, R, R, R, R, R, R, L, R, R, L},
    /* "/" */  {L, R, R, R, R, R, R, R, R, R, R, L, R, R, L},
    /* "+" */  {L, L, L, R, R, R, R, R, R, R, R, L, R, R, L},
    /* "-" */  {L, L, L, R, R, R, R, R, R, R, R, L, R, R, L},
    /* "<" */  {L, L, L, L, L, F, F, F, F, F, F, L, R, R, L},
    /* "<=" */ {L, L, L, L, L, F, F, F, F, F, F, L, R, R, L},
    /* ">" */  {L, L, L, L, L, F, F, F, F, F, F, L, R, R, L},
    /* "=>" */ {L, L, L, L, L, F, F, F, F, F, F, L, R, R, L},
    /* "==" */ {L, L, L, L, L, F, F, F, F, F, F, L, R, R, R},
    /* "!=" */ {L, L, L, L, L, F, F, F, F, F, F, L, R, R, L},
    /* "(" */  {L, L, L, L, L, F, L, L, L, L, L, L, E, F, L},
    /* ")" */  {F, R, R, R, R, R, R, R, R, R, R, F, R, R, F},
    /* "$" */  {L, L, L, L, L, F, L, L, L, L, L, L, F, F, L},
    /* "i" */  {R, R, R, R, R, R, R, R, R, R, R, F, R, R, F}
};


