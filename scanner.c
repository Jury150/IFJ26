/**
 * @brief Hlavny subor pre lexikalnu analyzu
 * @date 01.10. 2026
 * @authors Tym xplaskj00
 */

#include "scanner.h"

/**
 * Tabulka s klucovymi slovmi
 */
const Table keywords[] = {
    {"def", KW_DEF},
    {"do", KW_DO},
    {"Double", KW_DOUBLE},
    {"else", KW_ELSE},
    {"if", KW_IF},
    {"import", KW_IMPORT},
    {"Int", KW_INT},
    {"return", KW_RETURN},
    {"String", KW_STRING},
    {"then", KW_THEN},
    {"Unit", KW_UNIT},
    {"val", KW_VAL},
    {"var", KW_VAR},
    {"while", KW_WHILE}
};

/**
 * Hladanie klucovych slov, pouzitych v kode
 * @param keyword_counter - pocet poloziek v tabulke
 * @return Vracia mi token daneho klucoveho slova
 */
Token keyword_finder(const char *c){
    int keyword_counter = sizeof(keywords)/sizeof(keywords[0]);
    for (int i = 0; i < keyword_counter; i++){
        if (strcmp(c, keywords[i].keyword) == 0){
            return keywords[i].token;
        }
    }

    return T_IDENTIFICATOR;
}

/**
 * 
 */
void scanner_init(Scanner *scanner, FILE *input){
    *scanner = (Scanner){
        .input = input,
        .line = 1,
        .column = 1,
        .at_line_start = true,
        .token_count = 0
    };
}

/**
 * 
 */
static int scanner_read(Scanner *scanner){
    int character;
    if (scanner->has_pushback){
        character = scanner->pushback;
        scanner->has_pushback = false;
    } else {
        character = fgetc(scanner->input);
    }
    scanner->previous_line = scanner->line;
    scanner->previous_column = scanner->column;
    if (character == '\n'){
        scanner->line++;
        scanner->column = 1;
    } else if (character != EOF){
        scanner->column++;
    }
    return character;
}

/**
 * 
 */
static void scanner_unread(Scanner *scanner, int character){
    scanner->pushback = character;
    scanner->has_pushback = true;
    scanner->line = scanner->previous_line;
    scanner->column = scanner->previous_column;
}

/**
 * 
 */
static void scanner_token_position(Scanner *scanner){
    scanner->token = (ScannerTokenInfo){
        .line = scanner->previous_line,
        .column = scanner->previous_column,
        .indent = scanner->indent,
        .starts_line = !scanner->line_has_token,
        .newline_before = scanner->pending_newline,
        .space_before = scanner->pending_space
    };
}

/**
 * 
 */
static bool scanner_accept_token(Scanner *scanner){
    if (!scanner->line_has_token && scanner->leading_tab){
        return false;
    }
    scanner->line_has_token = true;
    scanner->pending_newline = false;
    scanner->pending_space = false;
    return true;
}

/**
 * 
 */
static void scanner_end_line(Scanner *scanner){
    scanner->line_has_token = false;
    scanner->indent = 0;
    scanner->leading_tab = false;
    scanner->at_line_start = true;
    scanner->pending_newline = true;
    scanner->pending_space = true;
}

/**
 * Hlavna funkcia v lexikalnej analyze
 * @param a - aktualne nacitany znak
 * @param qoute_count - pocet po sebe iducich uvodzoviek pri ukoncovani viacriadkoveho retazca
 * @param block_depth - hlbka vnorenia blokovych komentarov
 * @param comment_has_newline - blokovy komentar obsahuje novy riadok
 * @param state - aktualny stav automatu
 * @param separator_state - stav do ktoreho sa vratim po '_'
 * @param nonzero_after_zero - oznacuje nam ze celociselny zapis zacinajuci nulou, ma za sebou nenulove cislo
 * @return T_<...> -> vracia vysledny token
 * @return T_ERROR -> chyba = vrati 1
 * @return T_INTERNAL_ERROR -> chyba citania alebo alokacie
 * Mame tu pouzity switch a v nom su vsetky stavy z nasho navrhnuteho FSM
 * Niektore stavy museli byt kvoli implementacnym problemom doplnene!
 */
int get_token(Scanner *scanner, String *s){
    
    int a;
    int qoute_count = 0;
    size_t block_depth = 0;
    bool comment_has_newline = false;
    enum State state = START;
    enum State separator_state = NUMBER;
    bool nonzero_after_zero = false;
    strClear(s);

    while (1){
        a = scanner_read(scanner);
        if (a == EOF && ferror(scanner->input)){
            scanner->token_count++;
            return T_INTERNAL_ERROR;
        }

        switch(state){

            case START:

                if (a == EOF){
                    scanner_token_position(scanner);
                    scanner->line_has_token = false;
                    strClear(s);
                    scanner->token_count++;
                    return T_EOF;
                } else if (a == '\n'){
                    scanner_token_position(scanner);
                    bool had_token = scanner->line_has_token;
                    scanner_end_line(scanner);
                    if (!had_token){
                        continue;
                    }
                    scanner->token_count++;
                    return T_EOL;
                } else if (a == '\r' || a == '\t' || a == ' '){
                    scanner->pending_space = true;
                    if (scanner->at_line_start){
                        if (a == ' '){
                            scanner->indent++;
                        } else if (a == '\t'){
                            scanner->leading_tab = true;
                        }
                    }
                    continue;
                }

                scanner_token_position(scanner);
                scanner->at_line_start = false;
                if (a != '/' && !scanner_accept_token(scanner)){
                    scanner->token_count++;
                    return T_ERROR;
                }

                if (a == '@'){
                    scanner->token_count++;
                    return T_SIGN;
                } else if (a == '+'){
                    scanner->token_count++;
                    return T_PLUS;
                } else if (a == '*'){
                    scanner->token_count++;
                    return T_MULTIPLY;
                } else if (a == '-'){
                    scanner->token_count++;
                    return T_MINUS;
                } else if (a == '/'){
                    scanner->token_count++;
                    state = COMMENT;
                } else if (a == '='){
                    scanner->token_count++;
                    state = S_EQUAL;
                } else if (a == '>'){
                    scanner->token_count++;
                    state = S_RIGHT_BEAK;
                } else if (a == '<'){
                    scanner->token_count++;
                    state = S_LEFT_BEAK;
                } else if (a == ':'){
                    scanner->token_count++;
                    return T_COLON;
                    break;
                } else if (a == ','){
                    scanner->token_count++;
                    return T_COMMA;
                    break;
                } else if (a == ';'){
                    scanner->token_count++;
                    return T_SEMICOLON;
                    break;
                } else if (a == '('){
                    scanner->token_count++;
                    return T_LEFT_BRACKET;
                    break;
                } else if (a == ')'){
                    scanner->token_count++;
                    return T_RIGHT_BRACKET;
                    break;
                } else if (a == '!'){
                    state = S_NOT;
                } else if ((a >= 'a' && a <= 'z') || (a >= 'A' && a <= 'Z') || a == '_'){
                    if (strAddChar(s, a) != 0){
                        scanner->token_count++;
                        return T_INTERNAL_ERROR;
                    }
                    state = IDENTIFICATOR;
                } else if (a == '"'){
                    state = STRING_START;
                } else if ((a >= '1' && a <= '9')){
                    if (strAddChar(s, a) != 0){
                        scanner->token_count++;
                        return T_INTERNAL_ERROR;
                    }
                    state = NUMBER;
                } else if (a == '0'){
                    if (strAddChar(s, a) != 0){
                        scanner->token_count++;
                        return T_INTERNAL_ERROR;
                    }
                    state = NUM_ZERO;
                } else if (a == '.'){
                    if (strAddChar(s, a) != 0){
                        scanner->token_count++;
                        return T_INTERNAL_ERROR;
                    }
                    state = DOT_START;
                } else {
                    scanner->token_count++;
                    return T_ERROR;
                }
                break;

            case NUM_ZERO:
            case NUMBER:
                if (a >= '0' && a <= '9'){
                    if (s->str[0] == '0' && a != '0'){
                        nonzero_after_zero = true;
                    }
                    if (strAddChar(s, a) != 0){
                        scanner->token_count++;
                        return T_INTERNAL_ERROR;
                    }
                } else if (a == '.'){
                    if (strAddChar(s, a) != 0){
                        scanner->token_count++;
                        return T_INTERNAL_ERROR;
                    }
                    state = DOUBLE_START;
                } else if (a == '_'){
                    if (strAddChar(s, a) != 0){
                        scanner->token_count++;
                        return T_INTERNAL_ERROR;
                    }
                    separator_state = state;
                    state = UNDERSCORE_NUMBER;
                } else if (a == 'E' || a == 'e'){
                    if (strAddChar(s, a) != 0){
                        scanner->token_count++;
                        return T_INTERNAL_ERROR;
                    }
                    state = EXPONENT_START;
                } else {
                    if (nonzero_after_zero || (a >= 'a' && a <= 'z') ||
                        (a >= 'A' && a <= 'Z')){
                        scanner->token_count++;
                        return T_ERROR;
                    }
                    if (a != EOF){
                        scanner_unread(scanner, a);
                    }
                    scanner->token_count++;
                    return s->str[0] == '0' ? T_ZERO : T_NUMBER;
                }
                break;

            case UNDERSCORE_NUMBER:
                if (a >= '0' && a <= '9'){
                    if ((separator_state == NUM_ZERO || separator_state == NUMBER) &&
                        s->str[0] == '0' && a != '0'){
                        nonzero_after_zero = true;
                    }
                    if (strAddChar(s, a) != 0){
                        scanner->token_count++;
                        return T_INTERNAL_ERROR;
                    }
                    state = separator_state;
                } else {
                    scanner->token_count++;
                    return T_ERROR;
                }
                break;

            case DOT_START:
            case DOUBLE_START:
                if (a >= '0' && a <= '9'){
                    if (strAddChar(s, a) != 0){
                        scanner->token_count++;
                        return T_INTERNAL_ERROR;
                    }
                    state = DOUBLE;
                } else if (state == DOT_START){
                    if (a != EOF){
                        scanner_unread(scanner, a);
                    }
                    scanner->token_count++;
                    return T_DOT;
                } else {
                    scanner->token_count++;
                    return T_ERROR;
                }
                break;

            case DOUBLE:
            case EXPONENT:
                if (a >= '0' && a <= '9'){
                    if (strAddChar(s, a) != 0){
                        scanner->token_count++;
                        return T_INTERNAL_ERROR;
                    }
                } else if (a == '_'){
                    if (strAddChar(s, a) != 0){
                        scanner->token_count++;
                        return T_INTERNAL_ERROR;
                    }
                    separator_state = state;
                    state = UNDERSCORE_NUMBER;
                } else if (state == DOUBLE && (a == 'E' || a == 'e')){
                    if (strAddChar(s, a) != 0){
                        scanner->token_count++;
                        return T_INTERNAL_ERROR;
                    }
                    state = EXPONENT_START;
                } else if (a == 'd' || a == 'D'){
                    if (strAddChar(s, a) != 0){
                        scanner->token_count++;
                        return T_INTERNAL_ERROR;
                    }
                    state = DOUBLE_SUFFIX;
                } else {
                    if ((a >= 'a' && a <= 'z') || (a >= 'A' && a <= 'Z')){
                        scanner->token_count++;
                        return T_ERROR;
                    }
                    if (a != EOF){
                        scanner_unread(scanner, a);
                    }
                    scanner->token_count++;
                    return T_DOUBLE;
                }
                break;

            case EXPONENT_START:
                if (a == '+' || a == '-'){
                    if (strAddChar(s, a) != 0){
                        scanner->token_count++;
                        return T_INTERNAL_ERROR;
                    }
                    state = EXPONENT_SIGN;
                } else if (a >= '0' && a <= '9'){
                    if (strAddChar(s, a) != 0){
                        scanner->token_count++;
                        return T_INTERNAL_ERROR;
                    }
                    state = EXPONENT;
                } else {
                    scanner->token_count++;
                    return T_ERROR;
                }
                break;

            case EXPONENT_SIGN:
                if (a >= '0' && a <= '9'){
                    if (strAddChar(s, a) != 0){
                        scanner->token_count++;
                        return T_INTERNAL_ERROR;
                    }
                    state = EXPONENT;
                } else {
                    scanner->token_count++;
                    return T_ERROR;
                }
                break;

            case DOUBLE_SUFFIX:
                if ((a >= 'a' && a <= 'z') || (a >= 'A' && a <= 'Z') ||
                    (a >= '0' && a <= '9') || a == '_'){
                    scanner->token_count++;
                    return T_ERROR;
                }
                if (a != EOF){
                    scanner_unread(scanner, a);
                }
                scanner->token_count++;
                return T_DOUBLE;

            case COMMENT:
                if (a == '/'){
                    scanner->pending_space = true;
                    state = LINE_COMMENT;
                } else if (a == '*'){
                    scanner->pending_space = true;
                    block_depth = 1;
                    comment_has_newline = false;
                    state = EMBEDDED_COMMENT;
                } else {
                    if (a != EOF){
                        scanner_unread(scanner, a);
                    }
                    if (!scanner_accept_token(scanner)){
                        scanner->token_count++;
                        return T_ERROR;
                    }
                    scanner->token_count++;
                    return T_DIVIDE;
                }
                break;

            case LINE_COMMENT:
                if (a == EOF){
                    scanner_token_position(scanner);
                    scanner->line_has_token = false;
                    scanner->token_count++;
                    return T_EOF;
                }
                if (a == '\n'){
                    scanner_token_position(scanner);
                    bool had_token = scanner->line_has_token;
                    scanner_end_line(scanner);
                    state = START;
                    if (had_token){
                        scanner->token_count++;
                        return T_EOL;
                    }
                }
                break;

            case EMBEDDED_COMMENT:
                if (a == EOF){
                    scanner->token_count++;
                    return T_ERROR;
                } else if (a == '\n'){
                    comment_has_newline = true;
                } else if (a == '/'){
                    state = COMMENT_SLASH;
                } else if (a == '*'){
                    state = COMMENT_STAR;
                }
                break;

            case COMMENT_SLASH:
                if (a == EOF){
                    scanner->token_count++;
                    return T_ERROR;
                } else if (a == '*'){
                    block_depth++;
                    state = EMBEDDED_COMMENT;
                } else if (a != '/'){
                    if (a == '\n'){
                        comment_has_newline = true;
                    }
                    state = EMBEDDED_COMMENT;
                }
                break;

            case COMMENT_STAR:
                if (a == EOF){
                    scanner->token_count++;
                    return T_ERROR;
                } else if (a == '/'){
                    block_depth--;
                    if (block_depth == 0){
                        state = comment_has_newline ? COMMENT_TAIL : START;
                    } else {
                        state = EMBEDDED_COMMENT;
                    }
                } else if (a != '*'){
                    if (a == '\n'){
                        comment_has_newline = true;
                    }
                    state = EMBEDDED_COMMENT;
                }
                break;

            case COMMENT_TAIL:
                if (a == ' ' || a == '\t' || a == '\r'){
                    break;
                }
                if (a != '\n' && a != EOF){
                    scanner->token_count++;
                    return T_ERROR;
                }
                scanner_token_position(scanner);
                if (scanner->line_has_token){
                    scanner_end_line(scanner);
                    scanner->token_count++;
                    return T_EOL;
                }
                scanner_end_line(scanner);
                if (a == EOF){
                    scanner->token_count++;
                    return T_EOF;
                }
                state = START;
                break;

            case IDENTIFICATOR:
                if ((a >= 'a' && a <= 'z') || (a >= 'A' && a <= 'Z') || (a >= '0' && a <= '9') || a == '_'){
                    if (strAddChar(s, a) != 0){
                        scanner->token_count++;
                        return T_INTERNAL_ERROR;
                    }
                    continue;
                }
                if (a != EOF){
                    scanner_unread(scanner, a);
                }
                if (strcmp(s->str, "_") == 0){
                    scanner->token_count++;
                    return T_ERROR;
                }
                return keyword_finder(s->str);

            case S_EQUAL:
                if (a == '='){
                    scanner->token_count++;
                    return T_DOUBLE_EQUAL;
                }
                if (a != EOF){
                    scanner_unread(scanner, a);
                }
                scanner->token_count++;
                return T_EQUAL;

            case S_LEFT_BEAK:
                if (a == '='){
                    scanner->token_count++;
                    return T_LEFT_BEAK_EQUAL;
                }
                if (a != EOF){
                    scanner_unread(scanner, a);
                }
                scanner->token_count++;
                return T_LEFT_BEAK;

            case S_RIGHT_BEAK:
                if (a == '='){
                    scanner->token_count++;
                    return T_RIGHT_BEAK_EQUAL;
                }
                if (a != EOF){
                    scanner_unread(scanner, a);
                }
                scanner->token_count++;
                return T_RIGHT_BEAK;

            case S_NOT:
                if (a == '='){
                    scanner->token_count++;
                    return T_NOT_EQUAL;
                }
                if (a != EOF){
                    scanner_unread(scanner, a);
                }
                scanner->token_count++;
                return T_ERROR;
            
            case STRING_START:
                if (a == '"'){
                    state = TWO_QOUTE_STRING;
                } else if (a == EOF || a == '\n'){
                    scanner->token_count++;
                    return T_ERROR;
                } else {
                    scanner_unread(scanner, a);
                    state = STRING_LITERAL;
                }
                break;
            
            case TWO_QOUTE_STRING:
                if (a == '"'){
                    qoute_count = 0;
                    state = LONG_STRING_LITERAL;
                } else {
                    if (a != EOF){
                        scanner_unread(scanner, a);
                    }
                    scanner->token_count++;
                    return T_STRING;
                }
                break;
            
            case STRING_LITERAL:
                if (a == '"'){
                    scanner->token_count++;
                    return T_STRING;
                } else if (a == EOF || a == '\n'){
                    scanner->token_count++;
                    return T_ERROR;
                } else if (a == '\\'){
                    state = ESCAPE;
                } else {
                    if (strAddChar(s, a) != 0){
                        scanner->token_count++;
                        return T_INTERNAL_ERROR;
                    } 
                }
                break;

            case LONG_STRING_LITERAL:
                
                if (a == EOF){
                    scanner->token_count++;
                    return T_ERROR;
                } else if (a == '"'){
                    qoute_count++;
                    if (qoute_count == 3){
                        scanner->token_count++;
                        return T_LONG_STRING;
                    }
                } else {
                    while (qoute_count > 0){
                        if (strAddChar(s, '"') != 0){
                            scanner->token_count++;
                            return T_INTERNAL_ERROR;
                        }
                        qoute_count--;
                    }

                    if (strAddChar(s, a) != 0){
                        scanner->token_count++;
                        return T_INTERNAL_ERROR;
                    }
                }
                break;

            case ESCAPE:
                if (a == 'n'){
                    a = '\n';
                } else if (a == 'r'){
                    a = '\r';
                } else if (a == '"'){
                    a = '\"';
                } else if (a == 't'){
                    a = '\t';
                } else if (a == '\\'){
                    a = '\\';
                } else {
                    scanner->token_count++;
                    return T_ERROR;
                }

                if (strAddChar(s, a) != 0){
                    scanner->token_count++;
                    return T_INTERNAL_ERROR;
                }

                state = STRING_LITERAL;
               break;

            case PROLOG:
                scanner->token_count++;
                return T_ERROR;

            default:
                scanner->token_count++;
                return T_ERROR;
                break;
        }
    }

    return 0;
}
