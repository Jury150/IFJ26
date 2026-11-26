/**
 * @brief Hlavny subor pre lexikalnu analyzu
 * @date 01.10. 2026
 * @authors Tym xplaskj00
 */

#include "scanner.h"

/**
 * Tabulka s klucovymi slovmi
 */
const Table keywords[] = {{"def", KW_DEF},       {"do", KW_DO},         {"Double", KW_DOUBLE}, {"else", KW_ELSE},
                          {"if", KW_IF},         {"import", KW_IMPORT}, {"Int", KW_INT},       {"return", KW_RETURN},
                          {"String", KW_STRING}, {"then", KW_THEN},     {"Unit", KW_UNIT},     {"val", KW_VAL},
                          {"var", KW_VAR},       {"while", KW_WHILE},   {"true", KW_TRUE},     {"false", KW_FALSE},
                          {"Boolean", KW_BOOLEAN}};

/**
 * Hladanie klucovych slov, pouzitych v kode
 * @param keyword_counter - pocet poloziek v tabulke
 * @return Vracia mi token daneho klucoveho slova
 */
Token keyword_finder(const char *c) {
    int keyword_counter = sizeof(keywords) / sizeof(keywords[0]);
    for (int i = 0; i < keyword_counter; i++) {
        if (strcmp(c, keywords[i].keyword) == 0) {
            return keywords[i].token;
        }
    }

    return T_IDENTIFICATOR;
}

char *token_to_text(Token token) {
    switch (token) {
    case T_DOUBLE_EQUAL:
        return "==";
    case T_ERROR:
        return "error";
    case T_EQUAL:
        return "=";
    case T_NOT_EQUAL:
        return "!=";
    case T_RIGHT_BEAK_EQUAL:
        return ">=";
    case T_RIGHT_BEAK:
        return ">";
    case T_LEFT_BEAK_EQUAL:
        return "<=";
    case T_LEFT_BEAK:
        return "<";
    case T_COLON:
        return ":";
    case T_SEMICOLON:
        return ";";
    case T_COMMA:
        return ",";
    case T_RIGHT_BRACKET:
        return ")";
    case T_LEFT_BRACKET:
        return "(";
    case T_MINUS:
        return "-";
    case T_PLUS:
        return "+";
    case T_DIVIDE:
        return "/";
    case T_MULTIPLY:
        return "*";
    case T_NUMBER:
        return "number";
    case T_ZERO:
        return "zero";
    case T_DOUBLE:
        return "double";
    case T_IDENTIFICATOR:
        return "id";
    case T_COMMENT:
        return "T_COMMENT";
    case T_EMBEDDED_COMMENT:
        return "T_EMBEDDED_COMMENT";
    case T_STRING:
        return "T_STRING";
    case T_LONG_STRING:
        return "T_LONG_STRING";
    case T_MAIN_ANNOTATION:
        return "@main";
    case T_SIGN:
        return "@";
    case T_PROLOG:
        return "T_PROLOG";
    case KW_DEF:
        return "def";
    case KW_DO:
        return "do";
    case KW_DOUBLE:
        return "Double";
    case KW_ELSE:
        return "else";
    case KW_IF:
        return "if";
    case KW_IMPORT:
        return "import";
    case KW_INT:
        return "Int";
    case KW_STRING:
        return "String";
    case KW_THEN:
        return "then";
    case KW_UNIT:
        return "Unit";
    case KW_VAL:
        return "val";
    case KW_VAR:
        return "var";
    case KW_WHILE:
        return "while";
    case KW_RETURN:
        return "return";
    case KW_MAIN:
        return "main";
    case T_EOL:
        return "T_EOL";
    case T_EOF:
        return "T_EOF";
    case T_DOT:
        return ".";
    case T_INTERNAL_ERROR:
        return "T_INTERNAL_ERROR";
    case T_INTERP_STRING:
        return "T_INTERP_STRING";
    case T_INTERP_LONG_STRING:
        return "T_INTERP_LONG_STRING";
    case T_NOT:
        return "!";
    case T_AND:
        return "&&";
    case T_OR:
        return "||";
    case KW_TRUE:
        return "true";
    case KW_FALSE:
        return "false";
    case KW_BOOLEAN:
        return "Boolean";
    default:
        return "unknown";
    }
}


//nastavenie scanneru na zaciatok proste fresh new 
void scanner_init(Scanner *scanner, FILE *input) {
    *scanner = (Scanner){.input = input, .line = 1, .column = 1, .at_line_start = true, .token_count = 0};
}


// nacita znak a aktualizuje polohu
static int scanner_read(Scanner *scanner) {
    int character;
    if (scanner->has_pushback) {
        character = scanner->pushback;
        scanner->has_pushback = false; //nacita znak a oznaci nacitany za false  
    } else {
        character = fgetc(scanner->input); //cita dalsi znak
    }
    scanner->previous_line = scanner->line;
    scanner->previous_column = scanner->column;
    if (character == '\n') {
        scanner->line++;
        scanner->column = 1;
    } else if (character != EOF) {
        scanner->column++;
    }
    return character;
}

//ulozi nacitany znak do pushbacku a vrati sa pred neho 
static void scanner_unread(Scanner *scanner, int character) {
    scanner->pushback = character;
    scanner->has_pushback = true;
    scanner->line = scanner->previous_line;
    scanner->column = scanner->previous_column;
}

//uklada poziciu ako je riadok stlpec medzera atd  okolo tokenu
static void scanner_token_position(Scanner *scanner) {
    scanner->token = (ScannerTokenInfo){.line = scanner->previous_line,
                                        .column = scanner->previous_column,
                                        .indent = scanner->indent,
                                        .starts_line = !scanner->line_has_token,
                                        .newline_before = scanner->pending_newline,
                                        .space_before = scanner->pending_space};
}


static bool scanner_accept_token(Scanner *scanner) {
    if (!scanner->line_has_token && scanner->leading_tab) {
        scanner->error_type = E_LEADING_TAB;
        return false;
    }
    scanner->line_has_token = true;
    scanner->pending_newline = false;
    scanner->pending_space = false;
    return true;
}

//dorazili sme na koniec a nastavime atributy
static void scanner_end_line(Scanner *scanner) {
    scanner->line_has_token = false;
    scanner->indent = 0;
    scanner->leading_tab = false;
    scanner->at_line_start = true;
    scanner->pending_newline = true;
    scanner->pending_space = true;
}

/**
 * Nastavi chybu interpolovaneho retazca
 * @return T_ERROR -> lexikalna chyba 1
 */
static int interpolation_error(Scanner *scanner) {
    scanner->error_type = E_INVALID_INTERPOLATION;
    return T_ERROR;
}

/**
 * Overi, ci znak za '\' tvori povolenu escape sekvenciu (rovnake ako v beznom retazci)
 */
static bool is_valid_escape(int a) { return a == 'n' || a == 'r' || a == '"' || a == 't' || a == '\\'; }

/**
 * INTERPOLATEDS -> nacita vnoreny vyraz ${...} az po uzatvaraciu '}' a skopiruje ho do s
 * '{' uz je v s, vo vyraze nemoze byt dalsia '{' -> staci najst prvu '}' mimo retazcoveho literalu
 * @param is_long - true pri s"""...""" (vo vyraze je povoleny novy riadok)
 * @return 0 -> vyraz nacitany vratane '}'
 * @return T_ERROR -> neukonceny vyraz alebo retazec vo vyraze
 * @return T_INTERNAL_ERROR -> chyba alokacie
 */
static int scan_interpolated_expression(Scanner *scanner, String *s, bool is_long) {
    bool in_string = false;

    while (1) {
        int a = scanner_read(scanner);

        if (a == EOF || (a == '\n' && (in_string || !is_long))) {
            return interpolation_error(scanner);
        }
        if (strAddChar(s, a) != 0) {
            return T_INTERNAL_ERROR;
        }

        if (in_string && a == '\\') {
            a = scanner_read(scanner);
            if (a == EOF || a == '\n') {
                return interpolation_error(scanner);
            }
            if (strAddChar(s, a) != 0) {
                return T_INTERNAL_ERROR;
            }
        } else if (a == '"') {
            in_string = !in_string;
        } else if (!in_string && a == '}') {
            return 0;
        }
    }
}

/**
 * INTERPOLATEDS -> nacita interpolovany retazec po s" (uvodzovka uz je nacitana)
 * Obsah sa uklada surovy, escape sekvencie a '$' spracuje az parser, tu sa iba overia
 * @param quote_count - pocet po sebe iducich uvodzoviek pri ukoncovani s"""..."""
 * @return T_INTERP_STRING -> s"..."
 * @return T_INTERP_LONG_STRING -> s"""..."""
 * @return T_ERROR -> neukonceny retazec, neplatna escape sekvencia alebo neplatne pouzitie '$'
 * @return T_INTERNAL_ERROR -> chyba alokacie
 */
static int scan_interpolated(Scanner *scanner, String *s) {
    bool is_long = false;
    int quote_count = 0;
    strClear(s);

    int a = scanner_read(scanner);
    if (a == '"') {
        a = scanner_read(scanner);
        if (a != '"') { // s"" -> prazdny retazec
            if (a != EOF) {
                scanner_unread(scanner, a);
            }
            return T_INTERP_STRING;
        }
        is_long = true;
    } else if (a != EOF) {
        scanner_unread(scanner, a);
    }

    while (1) {
        a = scanner_read(scanner);

        if (a == EOF || (a == '\n' && !is_long)) {
            return interpolation_error(scanner);
        }

        if (is_long && a == '"') {
            quote_count++;
            if (quote_count == 3) {
                a = scanner_read(scanner);
                while (a == '"') { // s"""a"""" -> retazec ukoncuju posledne tri uvodzovky, obsah je a"
                    if (strAddChar(s, '"') != 0) {
                        return T_INTERNAL_ERROR;
                    }
                    a = scanner_read(scanner);
                }
                if (a != EOF) {
                    scanner_unread(scanner, a);
                }
                return T_INTERP_LONG_STRING;
            }
            continue;
        }
        while (quote_count > 0) { // menej ako tri uvodzovky su sucastou retazca
            if (strAddChar(s, '"') != 0) {
                return T_INTERNAL_ERROR;
            }
            quote_count--;
        }

        if (!is_long && a == '"') {
            return T_INTERP_STRING;
        }

        if (strAddChar(s, a) != 0) {
            return T_INTERNAL_ERROR;
        }

        if (a == '\\') {
            a = scanner_read(scanner);
            if (!is_valid_escape(a)) {
                return interpolation_error(scanner);
            }
            if (strAddChar(s, a) != 0) {
                return T_INTERNAL_ERROR;
            }
        } else if (a == '$') {
            a = scanner_read(scanner);
            if (a == '{') {
                if (strAddChar(s, a) != 0) {
                    return T_INTERNAL_ERROR;
                }
                int result = scan_interpolated_expression(scanner, s, is_long);
                if (result != 0) {
                    return result;
                }
            } else if (a == '$' || (a >= 'a' && a <= 'z') || (a >= 'A' && a <= 'Z') || a == '_') {
                if (strAddChar(s, a) != 0) { // zvysok identifikatora sa skopiruje ako bezne znaky
                    return T_INTERNAL_ERROR;
                }
            } else {
                return interpolation_error(scanner);
            }
        }
    }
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
int get_token(Scanner *scanner, String *s) {
    int a;
    int qoute_count = 0;
    size_t block_depth = 0;
    bool comment_has_newline = false;
    enum State state = START;
    enum State separator_state = NUMBER;
    bool nonzero_after_zero = false;
    strClear(s);

    if (scanner->pending_dot) {
        scanner->token = scanner->dot_token;
        scanner->pending_dot = false;
        return T_DOT;
    }

    while (1) {
        a = scanner_read(scanner);
        if (a == EOF && ferror(scanner->input)) {
            return T_INTERNAL_ERROR;
        }

        switch (state) {

        case START:

            if (a == EOF) {
                scanner_token_position(scanner);
                scanner->line_has_token = false;
                strClear(s);
                return T_EOF;
            } else if (a == '\n') {
                scanner_token_position(scanner);
                bool had_token = scanner->line_has_token;
                scanner_end_line(scanner);
                if (!had_token) {
                    continue;
                }
                return T_EOL;
            } else if (a == '\r' || a == '\t' || a == ' ') {
                scanner->pending_space = true;
                if (scanner->at_line_start) {
                    if (a == ' ') {
                        scanner->indent++;
                    } else if (a == '\t') {
                        scanner->leading_tab = true;
                    }
                }
                continue;
            }

            scanner_token_position(scanner);
            scanner->at_line_start = false;
            if (a != '/' && !scanner_accept_token(scanner)) {
                return T_ERROR;
            }

            if (a == '@') {
                char *suffix = "main";

                for (int i = 0; suffix[i] != '\0'; i++) {
                    if (scanner_read(scanner) != suffix[i])
                        return T_ERROR;
                }

                int next = scanner_read(scanner);

                if ((next >= 'a' && next <= 'z') || (next >= 'A' && next <= 'Z') || (next >= '0' && next <= '9') ||
                    next == '_')
                    return T_ERROR;

                if (next != T_EOF)
                    scanner_unread(scanner, next);

                return T_MAIN_ANNOTATION;
            } else if (a == '+') {
                return T_PLUS;
            } else if (a == '*') {
                return T_MULTIPLY;
            } else if (a == '-') {
                return T_MINUS;
            } else if (a == '/') {
                state = COMMENT;
            } else if (a == '=') {
                state = S_EQUAL;
            } else if (a == '>') {
                state = S_RIGHT_BEAK;
            } else if (a == '<') {
                state = S_LEFT_BEAK;
            } else if (a == ':') {
                return T_COLON;
                break;
            } else if (a == ',') {
                return T_COMMA;
                break;
            } else if (a == ';') {
                return T_SEMICOLON;
                break;
            } else if (a == '(') {
                return T_LEFT_BRACKET;
                break;
            } else if (a == ')') {
                return T_RIGHT_BRACKET;
                break;
            } else if (a == '!') {
                state = S_NOT;
            } else if (a == '&') {
                state = S_AMPERSAND;
            } else if (a == '|') {
                state = S_PIPE;
            } else if ((a >= 'a' && a <= 'z') || (a >= 'A' && a <= 'Z') || a == '_') {
                if (strAddChar(s, a) != 0) {
                    return T_INTERNAL_ERROR;
                }
                state = IDENTIFICATOR;
            } else if (a == '"') {
                state = STRING_START;
            } else if ((a >= '1' && a <= '9')) {
                if (strAddChar(s, a) != 0) {
                    return T_INTERNAL_ERROR;
                }
                state = NUMBER;
            } else if (a == '0') {
                if (strAddChar(s, a) != 0) {
                    return T_INTERNAL_ERROR;
                }
                state = NUM_ZERO;
            } else if (a == '.') {
                if (strAddChar(s, a) != 0) {
                    return T_INTERNAL_ERROR;
                }
                state = DOT_START;
            } else {
                scanner->error_type = E_INVALID_CHARACTER;
                return T_ERROR;
            }
            break;

        case NUM_ZERO:
        case NUMBER:
            if (a >= '0' && a <= '9') {
                if (s->str[0] == '0' && a != '0') {
                    nonzero_after_zero = true;
                }
                if (strAddChar(s, a) != 0) {
                    return T_INTERNAL_ERROR;
                }
            } else if (a == '.') {
                scanner->dot_token = (ScannerTokenInfo){.line = scanner->previous_line,
                                                        .column = scanner->previous_column,
                                                        .indent = scanner->indent,
                                                        .starts_line = false,
                                                        .newline_before = false,
                                                        .space_before = false};
                state = DOUBLE_START;
            } else if (a == '_') {
                if (strAddChar(s, a) != 0) {
                    return T_INTERNAL_ERROR;
                }
                separator_state = state;
                state = UNDERSCORE_NUMBER;
            } else if (a == 'E' || a == 'e') {
                if (strAddChar(s, a) != 0) {
                    return T_INTERNAL_ERROR;
                }
                state = EXPONENT_START;
            } else {
                if (nonzero_after_zero || (a >= 'a' && a <= 'z') || (a >= 'A' && a <= 'Z')) {
                    return T_ERROR;
                }
                if (a != EOF) {
                    scanner_unread(scanner, a);
                }

                return s->str[0] == '0' ? T_ZERO : T_NUMBER;
            }
            break;

        case UNDERSCORE_NUMBER:
            if (a >= '0' && a <= '9') {
                if ((separator_state == NUM_ZERO || separator_state == NUMBER) && s->str[0] == '0' && a != '0') {
                    nonzero_after_zero = true;
                }
                if (strAddChar(s, a) != 0) {
                    return T_INTERNAL_ERROR;
                }
                state = separator_state;
            } else {
                return T_ERROR;
            }
            break;

        case DOT_START:
        case DOUBLE_START:
            if (a >= '0' && a <= '9') {
                if (state == DOUBLE_START && strAddChar(s, '.') != 0) {
                    return T_INTERNAL_ERROR;
                }
                if (strAddChar(s, a) != 0) {
                    return T_INTERNAL_ERROR;
                }
                state = DOUBLE;
            } else if (state == DOUBLE_START &&
                       ((a >= 'a' && a <= 'z') || (a >= 'A' && a <= 'Z') || a == '_')) {
                scanner_unread(scanner, a);
                scanner->pending_dot = true;
                return s->str[0] == '0' ? T_ZERO : T_NUMBER;
            } else if (state == DOT_START) {
                if (a != EOF) {
                    scanner_unread(scanner, a);
                }
                return T_DOT;
            } else {
                return T_ERROR;
            }
            break;

        case DOUBLE:
        case EXPONENT:
            if (a >= '0' && a <= '9') {
                if (strAddChar(s, a) != 0) {
                    return T_INTERNAL_ERROR;
                }
            } else if (a == '_') {
                if (strAddChar(s, a) != 0) {
                    return T_INTERNAL_ERROR;
                }
                separator_state = state;
                state = UNDERSCORE_NUMBER;
            } else if (state == DOUBLE && (a == 'E' || a == 'e')) {
                if (strAddChar(s, a) != 0) {
                    return T_INTERNAL_ERROR;
                }
                state = EXPONENT_START;
            } else if (a == 'd' || a == 'D') {
                if (strAddChar(s, a) != 0) {
                    return T_INTERNAL_ERROR;
                }
                state = DOUBLE_SUFFIX;
            } else {
                if ((a >= 'a' && a <= 'z') || (a >= 'A' && a <= 'Z')) {
                    return T_ERROR;
                }
                if (a != EOF) {
                    scanner_unread(scanner, a);
                }

                return T_DOUBLE;
            }
            break;

        case EXPONENT_START:
            if (a == '+' || a == '-') {
                if (strAddChar(s, a) != 0) {
                    return T_INTERNAL_ERROR;
                }
                state = EXPONENT_SIGN;
            } else if (a >= '0' && a <= '9') {
                if (strAddChar(s, a) != 0) {
                    return T_INTERNAL_ERROR;
                }
                state = EXPONENT;
            } else {
                return T_ERROR;
            }
            break;

        case EXPONENT_SIGN:
            if (a >= '0' && a <= '9') {
                if (strAddChar(s, a) != 0) {
                    return T_INTERNAL_ERROR;
                }
                state = EXPONENT;
            } else {
                return T_ERROR;
            }
            break;

        case DOUBLE_SUFFIX:
            if ((a >= 'a' && a <= 'z') || (a >= 'A' && a <= 'Z') || (a >= '0' && a <= '9') || a == '_') {
                return T_ERROR;
            }
            if (a != EOF) {
                scanner_unread(scanner, a);
            }

            return T_DOUBLE;

        case COMMENT:
            if (a == '/') {
                scanner->pending_space = true;
                state = LINE_COMMENT;
            } else if (a == '*') {
                scanner->pending_space = true;
                block_depth = 1;
                comment_has_newline = false;
                state = EMBEDDED_COMMENT;
            } else {
                if (a != EOF) {
                    scanner_unread(scanner, a);
                }
                if (!scanner_accept_token(scanner)) {
                    return T_ERROR;
                }

                return T_DIVIDE;
            }
            break;

        case LINE_COMMENT:
            if (a == EOF) {
                scanner_token_position(scanner);
                scanner->line_has_token = false;
                return T_EOF;
            }
            if (a == '\n') {
                scanner_token_position(scanner);
                bool had_token = scanner->line_has_token;
                scanner_end_line(scanner);
                state = START;
                if (had_token) {
                    return T_EOL;
                }
            }
            break;

        case EMBEDDED_COMMENT:
            if (a == EOF) {
                return T_ERROR;
            } else if (a == '\n') {
                comment_has_newline = true;
            } else if (a == '/') {
                state = COMMENT_SLASH;
            } else if (a == '*') {
                state = COMMENT_STAR;
            }
            break;

        case COMMENT_SLASH:
            if (a == EOF) {
                return T_ERROR;
            } else if (a == '*') {
                block_depth++;
                state = EMBEDDED_COMMENT;
            } else if (a != '/') {
                if (a == '\n') {
                    comment_has_newline = true;
                }
                state = EMBEDDED_COMMENT;
            }
            break;

        case COMMENT_STAR:
            if (a == EOF) {

                return T_ERROR;
            } else if (a == '/') {
                block_depth--;
                if (block_depth == 0) {
                    state = comment_has_newline ? COMMENT_TAIL : START;
                } else {
                    state = EMBEDDED_COMMENT;
                }
            } else if (a != '*') {
                if (a == '\n') {
                    comment_has_newline = true;
                }
                state = EMBEDDED_COMMENT;
            }
            break;

        case COMMENT_TAIL:
            if (a == ' ' || a == '\t' || a == '\r') {
                break;
            }
            if (a != '\n' && a != EOF) {
                return T_ERROR;
            }
            scanner_token_position(scanner);
            if (scanner->line_has_token) {
                scanner_end_line(scanner);
                return T_EOL;
            }
            scanner_end_line(scanner);
            if (a == EOF) {
                return T_EOF;
            }
            state = START;
            break;

        case IDENTIFICATOR:
            if ((a >= 'a' && a <= 'z') || (a >= 'A' && a <= 'Z') || (a >= '0' && a <= '9') || a == '_') {
                if (strAddChar(s, a) != 0) {
                    return T_INTERNAL_ERROR;
                }
                continue;
            }
            // INTERPOLATEDS -> s a hned za nim uvodzovka (bez medzery) zacina interpolovany retazec
            if (a == '"' && strcmp(s->str, "s") == 0) {
                return scan_interpolated(scanner, s);
            }
            if (a != EOF) {
                scanner_unread(scanner, a);
            }
            if (strcmp(s->str, "_") == 0) {
                return T_ERROR;
            }
            return keyword_finder(s->str);

        case S_EQUAL:
            if (a == '=') {
                return T_DOUBLE_EQUAL;
            }
            if (a != EOF) {
                scanner_unread(scanner, a);
            }
            return T_EQUAL;

        case S_LEFT_BEAK:
            if (a == '=') {
                return T_LEFT_BEAK_EQUAL;
            }
            if (a != EOF) {
                scanner_unread(scanner, a);
            }
            return T_LEFT_BEAK;

        case S_RIGHT_BEAK:
            if (a == '=') {
                return T_RIGHT_BEAK_EQUAL;
            }
            if (a != EOF) {
                scanner_unread(scanner, a);
            }
            return T_RIGHT_BEAK;

        case S_NOT:
            if (a == '=') {
                return T_NOT_EQUAL;
            }
            if (a != EOF) {
                scanner_unread(scanner, a);
            }
            return T_NOT; // BOOLTHEN -> unarna negacia

        case S_AMPERSAND: // BOOLTHEN -> povolene je iba &&
            if (a == '&') {
                return T_AND;
            }
            scanner->error_type = E_INVALID_CHARACTER;
            return T_ERROR;

        case S_PIPE: // BOOLTHEN -> povolene je iba ||
            if (a == '|') {
                return T_OR;
            }
            scanner->error_type = E_INVALID_CHARACTER;
            return T_ERROR;

        case STRING_START:
            if (a == '"') {
                state = TWO_QOUTE_STRING;
            } else if (a == EOF || a == '\n') {
                return T_ERROR;
            } else {
                scanner_unread(scanner, a);
                state = STRING_LITERAL;
            }
            break;

        case TWO_QOUTE_STRING:
            if (a == '"') {
                qoute_count = 0;
                state = LONG_STRING_LITERAL;
            } else {
                if (a != EOF) {
                    scanner_unread(scanner, a);
                }
                return T_STRING;
            }
            break;

        case STRING_LITERAL:
            if (a == '"') {
                return T_STRING;
            } else if (a == EOF || a == '\n') {
                return T_ERROR;
            } else if (a == '\\') {
                state = ESCAPE;
            } else {
                if (strAddChar(s, a) != 0) {
                    return T_INTERNAL_ERROR;
                }
            }
            break;

        case LONG_STRING_LITERAL:
            if (a == EOF) {
                return T_ERROR;
            } else if (a == '"') {
                qoute_count++;
                if (qoute_count == 3) {
                    return T_LONG_STRING;
                }
            } else {
                while (qoute_count > 0) {
                    if (strAddChar(s, '"') != 0) {
                        return T_INTERNAL_ERROR;
                    }
                    qoute_count--;
                }

                if (strAddChar(s, a) != 0) {
                    return T_INTERNAL_ERROR;
                }
            }
            break;

        case ESCAPE:
            if (a == 'n') {
                a = '\n';
            } else if (a == 'r') {
                a = '\r';
            } else if (a == '"') {
                a = '\"';
            } else if (a == 't') {
                a = '\t';
            } else if (a == '\\') {
                a = '\\';
            } else {
                return T_ERROR;
            }

            if (strAddChar(s, a) != 0) {
                return T_INTERNAL_ERROR;
            }

            state = STRING_LITERAL;
            break;

        case PROLOG:
            return T_ERROR;

        default:
            return T_ERROR;
            break;
        }
    }

    return 0;
}
