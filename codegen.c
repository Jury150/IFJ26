/**
 * @brief Subor pre generovanie vysledneho kodu
 * @authors Tym xplaskj00
 */


#include "codegen.h"

#include <stdio.h>
#include <stdlib.h>

static unsigned temporary_id; // Pocitadlo na vytvaranie jedinecnych navest
static unsigned return_label; // Spolocne navestie ukoncenia prave generovanej funkcie
static DataType current_return_type; // Navratovy typ prave generovanej funkcie
static const Node *generated_program; // AST celeho programu na vyhladavanie definicii volanych funkcii
static int generate_expression(const Node *expression); // Vygeneruje vyraz a jeho vysledok ponecha na datovom zasobniku
static int generate_print_argument(const Node *arg); // Vygeneruje vypis argumentu funkcie 'print'

// Zapise obsah retazca v escape formate IFJcode26
// Biele, riadiace a ne-ASCII znaky, mriezku a spatne lomitko
// zapisuje ako spatne lomitko a trojciferne desiatkove cislo
static void generate_escaped_string(const char *text) {
    for (const unsigned char *p = (const unsigned char *)text; *p; ++p) {
        if (*p <= 32 || *p >= 127 || *p == '#' || *p == '\\') {
            printf("\\%03u", (unsigned)*p);
        } else {
            putchar(*p);
        }
    }
}

// Vygeneruje instrukciu WRITE na vypis retazcovej konstanty
// Koniec riadka ukoncuje instrukciu, nepridava sa do retazca
static void generate_string(const char *text) {
    fputs("WRITE string@", stdout);
    generate_escaped_string(text);
    putchar('\n');
}

// Vygeneruje instrukciu PUSHS na vlozenie retazcovej konstanty na datovy zasobnik
// Vracia 0 pri uspechu
// 99 pri chybe zapisu
static int generate_push_string(const char *text) {
    fputs("PUSHS string@", stdout);
    generate_escaped_string(text);
    putchar('\n');
    return ferror(stdout) ? 99 : 0;
}

// Overi ze uzol predstavuje volanie zadanej funkcie
// a obsahuje uzol ARGS s ocakavanym poctom argumentov
// Nekontroluje datove typy argumentov
static bool call_has_arguments(const Node *call, const char *name, size_t count) {
    return call != NULL && call->type == NODE_FUNCALL && call->value != NULL && strcmp(call->value, name) == 0 &&
           call->count == 1 && call->children[0] != NULL && call->children[0]->type == NODE_ARGS &&
           call->children[0]->count == count;
}

// Vyhlada definiciu pouzivatelskej funkcie podla mena
// medzi priamymi potomkami uzla PROGRAM
// Vracia ukazovatel do existujuceho AST
// Pri nenajdeni NULL
static const Node *find_function(const char *name) {
    if (generated_program == NULL || name == NULL) {
        return NULL;
    }

    for (size_t i = 0; i < generated_program->count; i++) {
        const Node *function = generated_program->children[i];

        if (function != NULL && function->type == NODE_FUNDEF && function->value != NULL &&
            strcmp(function->value, name) == 0) {
            return function;
        }
    }

    return NULL;
}

// Vygeneruje volanie pouzivatelskej funkcie
// Argumenty vyhodnoti zlava doprava a ulozi ich na datovy zasobnik
// Volana funkcia prevezme argumenty a ponecha na zasobniku vysledok
// Vracia 0 pri uspechu
// 99 pri chybe struktury alebo zapisu
static int generate_user_call(const Node *call) {
    if (call == NULL) {
        return 99;
    }

    // Vyhladanie definicie a overenie struktury volania
    const Node *function = find_function(call->value);

    if (function == NULL || function->count != 3) {
        fprintf(stderr, "codegen: unsupported function call\n");
        return 99;
    }

    const Node *params = function->children[0];

    if (params == NULL || params->type != NODE_PARAMS) {
        return 99;
    }

    if (!call_has_arguments(call, function->value, params->count)) {
        return 99;
    }

    const Node *args = call->children[0];

    // Kazdy argument ponecha svoju hodnotu na zasobniku
    // Posledny argument bude navrchu a funkcia ho prevezme ako prvy
    for (size_t i = 0; i < args->count; i++) {
        int result = generate_expression(args->children[i]);

        if (result != 0) {
            return result;
        }
    }

    // Skok na vstupne navestie funkcie s ulozenim navratovej adresy
    printf("CALL $fn_%s\n", function->value);

    return ferror(stdout) ? 99 : 0;
}

// Vygeneruje zistenie ASCII kodu znaku na zadanom indexe
// Pri indexe mimo rozsahu ponecha vysledok '-1'
// Vysledok vlozi na datovy zasobnik
static int generate_ord(const Node *call) {
    if (!call_has_arguments(call, "ord", 2))
        return 99;

    const Node *args = call->children[0];
    if (generate_expression(args->children[0]) != 0 || generate_expression(args->children[1]) != 0)
        return 99;

    unsigned string = 1;
    unsigned index = 2;
    unsigned length = 3;
    unsigned result = 4;
    unsigned valid = 5;
    unsigned label = ++temporary_id;

    // Prevzatie indexu a retazca zo zasobnika -> prevoleny vysledok je '-1'
    printf("POPS LF@tmp%u\n", index);
    printf("POPS LF@tmp%u\n", string);
    printf("MOVE LF@tmp%u int@-1\n", result);
    printf("STRLEN LF@tmp%u LF@tmp%u\n", length, string);
    printf("LT LF@tmp%u LF@tmp%u int@0\n", valid, index);
    printf("JUMPIFEQ $ord_end_%u LF@tmp%u bool@true\n", label, valid);
    printf("LT LF@tmp%u LF@tmp%u LF@tmp%u\n", valid, index, length); // Overenie 0 <= index < dlzka -> platny index sa spracuje cez STRI2INT
    printf("JUMPIFNEQ $ord_end_%u LF@tmp%u bool@true\n", label, valid);
    printf("STRI2INT LF@tmp%u LF@tmp%u LF@tmp%u\n", result, string, index);
    printf("LABEL $ord_end_%u\n", label);
    printf("PUSHS LF@tmp%u\n", result);
    return ferror(stdout) ? 99 : 0;
}

// Vygeneruje prevod ASCII kodu na jednoznakovy retazec
// INT2CHARS nahradi argument na zasobniku vyslednym retazcom
// Hodnotu mimo rozsahu odmietne interpret chybou '58'
static int generate_chr(const Node *call) {
    if (!call_has_arguments(call, "chr", 1))
        return 99;

    int result = generate_expression(call->children[0]->children[0]);

    if (result != 0)
        return result;

    fputs("INT2CHARS\n", stdout);

    return ferror(stdout) ? 99 : 0;
}

// Generuje 'strLength', 'toInt'
// Spracuje jeden argument a vysledok necha na datovom zasobniku
static int generate_unary_builtin(const Node *call) {
    if (call == NULL || call->value == NULL) {
        return 99;
    }

    bool is_length = strcmp(call->value, "strLength") == 0;
    bool is_to_int = strcmp(call->value, "toInt") == 0 || strcmp(call->value, "$valmem_toInt") == 0;
    bool is_floor = strcmp(call->value, "$valmem_floor") == 0;

    if (!is_length && !is_to_int && !is_floor) {
        return 99;
    }

    if (!call_has_arguments(call, call->value, 1)) {
        return 99;
    }

    int result = generate_expression(call->children[0]->children[0]);
    if (result != 0) {
        return result;
    }

    fputs("POPS LF@tmp1\n", stdout);

    if (is_length) {
        fputs("STRLEN LF@tmp1 LF@tmp1\n", stdout);
    } else if (is_floor) {
        unsigned label = ++temporary_id;
        fputs("MOVE LF@tmp2 LF@tmp1\n", stdout);
        fputs("EQ LF@tmp3 LF@tmp1 float@0x0p+0\n", stdout);
        printf("JUMPIFEQ $floor_done_%u LF@tmp3 bool@true\n", label);
        fputs("FLOAT2INT LF@tmp2 LF@tmp1\n", stdout);
        fputs("INT2FLOAT LF@tmp2 LF@tmp2\n", stdout);
        fputs("GT LF@tmp3 LF@tmp2 LF@tmp1\n", stdout);
        printf("JUMPIFNEQ $floor_done_%u LF@tmp3 bool@true\n", label);
        fputs("SUB LF@tmp2 LF@tmp2 float@0x1p+0\n", stdout);
        printf("LABEL $floor_done_%u\n", label);
        fputs("MOVE LF@tmp1 LF@tmp2\n", stdout);
    } else {
        fputs("FLOAT2INT LF@tmp1 LF@tmp1\n", stdout);
    }

    fputs("PUSHS LF@tmp1\n", stdout);

    return ferror(stdout) ? 99 : 0;
}

// Vygeneruje podretazec z intervalu [start, end)
// Overi nezaporne indexy ich poradie a hranice retazca
// Neplatny rozsah ukonci vykonavanie cieloveho programu kodom '40'
// Platny podretazec zostavi po znakoch a vlozi na zasobnik
static int generate_substr(const Node *call) {
    if (!call_has_arguments(call, "subStr", 3)) {
        return 99;
    }

    const Node *args = call->children[0];

    for (size_t i = 0; i < args->count; i++) {
        int result = generate_expression(args->children[i]);

        if (result != 0) {
            return result;
        }
    }

    // tmp1 = retazec, tmp2 = start, tmp3 = end
    unsigned label = ++temporary_id;
    fputs("POPS LF@tmp3\n"
          "POPS LF@tmp2\n"
          "POPS LF@tmp1\n",
          stdout);

    fputs("LT LF@tmp4 LF@tmp2 int@0\n", stdout);
    printf("JUMPIFEQ $substr_error_%u LF@tmp4 bool@true\n", label);

    fputs("LT LF@tmp4 LF@tmp3 int@0\n", stdout);
    printf("JUMPIFEQ $substr_error_%u LF@tmp4 bool@true\n", label);

    fputs("GT LF@tmp4 LF@tmp2 LF@tmp3\n", stdout);
    printf("JUMPIFEQ $substr_error_%u LF@tmp4 bool@true\n", label);

    fputs("STRLEN LF@tmp5 LF@tmp1\n", stdout);

    fputs("LT LF@tmp4 LF@tmp2 LF@tmp5\n", stdout);
    printf("JUMPIFEQ $substr_error_%u LF@tmp4 bool@false\n", label);

    fputs("GT LF@tmp4 LF@tmp3 LF@tmp5\n", stdout);
    printf("JUMPIFEQ $substr_error_%u LF@tmp4 bool@true\n", label);

    fputs("MOVE LF@tmp4 string@\n", stdout);

    printf("LABEL $substr_loop_%u\n", label);
    printf("JUMPIFEQ $substr_end_%u LF@tmp2 LF@tmp3\n", label);

    fputs("GETCHAR LF@tmp5 LF@tmp1 LF@tmp2\n"
          "CONCAT LF@tmp4 LF@tmp4 LF@tmp5\n"
          "ADD LF@tmp2 LF@tmp2 int@1\n",
          stdout);

    printf("JUMP $substr_loop_%u\n", label);

    printf("LABEL $substr_end_%u\n", label);
    fputs("PUSHS LF@tmp4\n", stdout);
    printf("JUMP $substr_done_%u\n", label);

    printf("LABEL $substr_error_%u\n", label);
    fputs("EXIT int@40\n", stdout);

    printf("LABEL $substr_done_%u\n", label);

    return ferror(stdout) ? 99 : 0;
}

// Vygeneruje prevod hodnoty na retazec podla typu doplneneho semantikou
// 'Int' a 'Double' prevedie konverznymi instrukciami
// 'String' a 'Unit' necha bez zmeny
// 'Boolean' prevedie vetvenim na retazec 'true' alebo 'false'
// Vysledny retazec zostava na datovom zasobniku
static int generate_to_str(const Node *call) {
    if (!call_has_arguments(call, "toStr", 1)) {
        return 99;
    }

    const Node *argument = call->children[0]->children[0];

    if (argument == NULL) {
        return 99;
    }

    int result = generate_expression(argument);

    if (result != 0) {
        return result;
    }

    switch (argument->data_type) {
    case TYPE_INT:
        fputs("INT2STRS\n", stdout);
        break;

    case TYPE_DOUBLE:
        fputs("FLOAT2STRS\n", stdout);
        break;

    case TYPE_STRING:
    case TYPE_UNIT:
        break;

    case TYPE_BOOL: { // BOOLTHEN -> "true" / "false", instrukcia na prevod neexistuje
        unsigned label = ++temporary_id;
        fputs("PUSHS bool@true\n", stdout);
        printf("JUMPIFEQS $tostr_true_%u\n", label);
        fputs("PUSHS string@false\n", stdout);
        printf("JUMP $tostr_end_%u\n", label);
        printf("LABEL $tostr_true_%u\n", label);
        fputs("PUSHS string@true\n", stdout);
        printf("LABEL $tostr_end_%u\n", label);
        break;
    }

    default:
        return 99;
    }

    return ferror(stdout) ? 99 : 0;
}

// BOOLTHEN -> zkratove vyhodnotenie && a ||
// ak lavy operand rozhodne vysledok (false pri &&, true pri ||), pravy sa nevyhodnoti
static int generate_logical(const Node *expression) {
    bool is_and = strcmp(expression->value, "&&") == 0;
    const char *short_value = is_and ? "bool@false" : "bool@true";
    unsigned label = ++temporary_id;

    if (generate_expression(expression->children[0]) != 0)
        return 99;

    printf("PUSHS %s\n", short_value);
    printf("JUMPIFEQS $logic_short_%u\n", label);

    if (generate_expression(expression->children[1]) != 0)
        return 99;

    printf("JUMP $logic_end_%u\n", label);
    printf("LABEL $logic_short_%u\n", label);
    printf("PUSHS %s\n", short_value);
    printf("LABEL $logic_end_%u\n", label);

    return ferror(stdout) ? 99 : 0;
}

// Rekurzivne generuje kod vyrazu podla druhu uzla AST
// Pri uspesnom vykonani cieloveho kodu zostane vysledok na zasobniku
// Typy a potrebne konverzie su pripravene semantickou analyzou
// 0 -> uspech
// 99 -> chyba / nepodporovany uzol
static int generate_expression(const Node *expression) {
    if (expression == NULL)
        return 99;

    switch (expression->type) {
    case NODE_INT:
        printf("PUSHS int@%s\n", expression->value);
        return 0;
    case NODE_DOUBLE: { // Desatinnu lexemu prevedieme na hodnotu a zapiseme vo formate '%a'
        char *end = NULL;
        double value = strtod(expression->value, &end);
        if (end == expression->value || *end != '\0')
            return 99;
        printf("PUSHS float@%a\n", value);
        return 0;
    }
    case NODE_STRING:
        return generate_push_string(expression->value ? expression->value : "");
    case NODE_UNIT:
        fputs("PUSHS string@()\n", stdout);
        return 0;
    case NODE_BOOL: // BOOLTHEN
        printf("PUSHS bool@%s\n", expression->value);
        return 0;
    case NODE_NOT: // BOOLTHEN
        if (expression->count != 1 || generate_expression(expression->children[0]) != 0)
            return 99;
        fputs("NOTS\n", stdout);
        return 0;
    case NODE_IDENTIFIER: // Premennu adresujeme cez 'var_id' pre rozlisenie rovnakych mien v rovnakych rozsahoch
        printf("PUSHS LF@v%u\n", expression->var_id);
        return 0;
    // Vstavane funkcie maju vlastne generovanie
    case NODE_FUNCALL: {
        if (expression->value != NULL && strcmp(expression->value, "print") == 0) {
            if (!call_has_arguments(expression, "print", 1)) {
                return 99;
            }

            int result = generate_print_argument(expression->children[0]->children[0]);

            if (result != 0) {
                return result;
            }

            fputs("PUSHS string@()\n", stdout);

            return ferror(stdout) ? 99 : 0;
        }
        if (expression->value != NULL && strcmp(expression->value, "toStr") == 0) {
            return generate_to_str(expression);
        }
        if (expression->value != NULL && strcmp(expression->value, "subStr") == 0) {
            return generate_substr(expression);
        }
        if (expression->value != NULL &&
            (strcmp(expression->value, "strLength") == 0 || strcmp(expression->value, "toInt") == 0 ||
             strcmp(expression->value, "$valmem_toInt") == 0 ||
             strcmp(expression->value, "$valmem_floor") == 0)) {
            return generate_unary_builtin(expression);
        }
        if (expression->value != NULL && strcmp(expression->value, "ord") == 0)
            return generate_ord(expression);
        if (expression->value != NULL && strcmp(expression->value, "chr") == 0)
            return generate_chr(expression);

        const char *target_type = NULL;
        if (expression->value != NULL && strcmp(expression->value, "readLine") == 0) {
            target_type = "string";
        } else if (expression->value != NULL && strcmp(expression->value, "readInt") == 0) {
            target_type = "int";
        } else if (expression->value != NULL && strcmp(expression->value, "readDouble") == 0) {
            target_type = "float";
        } else if (expression->value != NULL && strcmp(expression->value, "readBoolean") == 0) {
            target_type = "bool"; // BOOLTHEN
        }

        if (target_type == NULL) {
            return generate_user_call(expression);
        }

        if (expression->count != 1 || expression->children[0] == NULL || expression->children[0]->type != NODE_ARGS ||
            expression->children[0]->count != 0) {
            fprintf(stderr, "codegen: unsupported input function call\n");
            return 99;
        }
        unsigned label = ++temporary_id;

        printf("READ LF@tmp1 %s\n", target_type); // Nacitanie hodnoty

        fputs("TYPE LF@tmp2 LF@tmp1\n", stdout);
        printf("JUMPIFNEQ $read_done_%u LF@tmp2 string@nil\n", label);

        if (strcmp(target_type, "int") == 0) { // Hodnotu mimo rozsahu 32-bit 'Int' nahradime 0
            fputs("MOVE LF@tmp1 int@0\n", stdout);
        } else if (strcmp(target_type, "float") == 0) {
            fputs("MOVE LF@tmp1 float@0x0p+0\n", stdout);
        } else if (strcmp(target_type, "bool") == 0) {
            fputs("MOVE LF@tmp1 bool@false\n", stdout);
        } else {
            fputs("MOVE LF@tmp1 string@\n", stdout);
        }

        printf("LABEL $read_done_%u\n", label);

        if (strcmp(target_type, "int") == 0) {
            fputs("LT LF@tmp2 LF@tmp1 int@-2147483648\n", stdout);
            printf("JUMPIFEQ $read_range_error_%u LF@tmp2 bool@true\n", label);

            fputs("GT LF@tmp2 LF@tmp1 int@2147483647\n", stdout);
            printf("JUMPIFEQ $read_range_error_%u LF@tmp2 bool@true\n", label);

            printf("JUMP $read_range_done_%u\n", label);

            printf("LABEL $read_range_error_%u\n", label);
            fputs("MOVE LF@tmp1 int@0\n", stdout);

            printf("LABEL $read_range_done_%u\n", label);
        }

        fputs("PUSHS LF@tmp1\n", stdout);

        return ferror(stdout) ? 99 : 0;
    }
    case NODE_INT2FLOAT: // Konverzia vyznacena v AST semantikou
        if (expression->count != 1)
            return 99;
        if (generate_expression(expression->children[0]) != 0)
            return 99;
        fputs("INT2FLOATS\n", stdout);
        return 0;
    case NODE_UNARY_MINUS: // 'Double' neg nasobenim -1.0 a 'Int' neg odcitanim hodnoty od nuly
        if (expression->count != 1)
            return 99;
        if (expression->data_type == TYPE_DOUBLE) {
            fputs("PUSHS float@-0x1p+0\n", stdout);
        } else {
            fputs("PUSHS int@0\n", stdout);
        }
        if (generate_expression(expression->children[0]) != 0)
            return 99;
        if (expression->data_type == TYPE_DOUBLE) {
            fputs("MULS\n", stdout);
        } else {
            fputs("SUBS\n", stdout);
        }
        return 0;
    case NODE_BINOP: { // Spracovanie operatorov + operandov
        if (expression->count != 2 || expression->value == NULL)
            return 99;
        if (strcmp(expression->value, "&&") == 0 || strcmp(expression->value, "||") == 0)
            return generate_logical(expression);
        if (generate_expression(expression->children[0]) != 0 || generate_expression(expression->children[1]) != 0)
            return 99;

        if (strcmp(expression->value, "+") == 0 && expression->data_type == TYPE_STRING) {
            unsigned right = 1;
            unsigned left = 2;
            unsigned result = 3;
            printf("POPS LF@tmp%u\n", right);
            printf("POPS LF@tmp%u\n", left);
            printf("CONCAT LF@tmp%u LF@tmp%u LF@tmp%u\n", result, left, right);
            printf("PUSHS LF@tmp%u\n", result);
            return 0;
        }

        if (strcmp(expression->value, "+") == 0)
            fputs("ADDS\n", stdout);
        else if (strcmp(expression->value, "-") == 0)
            fputs("SUBS\n", stdout);
        else if (strcmp(expression->value, "*") == 0)
            fputs("MULS\n", stdout);
        else if (strcmp(expression->value, "/") == 0) {
            fputs(expression->data_type == TYPE_INT ? "IDIVS\n" : "DIVS\n", stdout);
        } else if (strcmp(expression->value, "<") == 0)
            fputs("LTS\n", stdout);
        else if (strcmp(expression->value, ">") == 0)
            fputs("GTS\n", stdout);
        else if (strcmp(expression->value, "==") == 0)
            fputs("EQS\n", stdout);
        else if (strcmp(expression->value, "<=") == 0)
            fputs("GTS\nNOTS\n", stdout);
        else if (strcmp(expression->value, ">=") == 0)
            fputs("LTS\nNOTS\n", stdout);
        else if (strcmp(expression->value, "!=") == 0)
            fputs("EQS\nNOTS\n", stdout);
        else
            return 99;
        return 0;
    }
    default:
        fprintf(stderr, "codegen: expression %s is not supported yet\n", node_type_name(expression->type));
        return 99;
    }
}

// Vygeneruje vypis argumentu bez pridania noveho riadku
// Konstanty a premenne vypisuje priamo instrukciou 'WRITE'
// Ostatne vyrazy najprv vyhodnoti a ich vysledok odoberie zo zasobnika
// do pomocnej premennej a vypise
static int generate_print_argument(const Node *arg) {
    if (arg == NULL)
        return 99;

    switch (arg->type) {
    case NODE_INT:
        printf("WRITE int@%s\n", arg->value);
        return 0;
    case NODE_DOUBLE: {
        char *end = NULL;
        double value = strtod(arg->value, &end);
        if (end == arg->value || *end != '\0')
            return 99;
        printf("WRITE float@%a\n", value);
        return 0;
    }
    case NODE_STRING:
        generate_string(arg->value ? arg->value : "");
        return 0;
    case NODE_UNIT:
        fputs("WRITE string@()\n", stdout);
        return 0;
    case NODE_IDENTIFIER:
        printf("WRITE LF@v%u\n", arg->var_id);
        return 0;
    default:

        if (generate_expression(arg) != 0)
            return 99;
        {
            unsigned result = 1;
            printf("POPS LF@tmp%u\n", result);
            printf("WRITE LF@tmp%u\n", result);
        }
        return 0;
    }
}

// Generuje prikaz alebo blok prikazov 
// Nepouzite vysledky vyrazov a volani odstranuje zo zasobnika
// 'return' ponecha potrebnu navratovu hodnotu a skoci na koniec funkcie
static int generate_statement(const Node *statement) {
    if (statement == NULL)
        return 99;

    // Vyhodnotenie navratovej hodnoty a skok na spolocny koniec funkcie
    // Pri navratovom type 'Unit' sa hodnota vyrazu zahodi
    if (statement->type == NODE_RETURN) {
        if (statement->count > 1) {
            return 99;
        }

        if (statement->count == 1) {
            int result = generate_expression(statement->children[0]);

            if (result != 0) {
                return result;
            }

            if (current_return_type == TYPE_UNIT) {
                fputs("POPS LF@tmp1\n", stdout);
            }
        } else if (current_return_type != TYPE_UNIT) {
            return 99;
        }

        printf("JUMP $return_%u\n", return_label);
        return 0;
    }

    // Prikazy bloku generujeme v poradi ich zapisu
    if (statement->type == NODE_BLOCK) {
        for (size_t i = 0; i < statement->count; i++) {
            int result = generate_statement(statement->children[i]);
            if (result != 0) {
                return result;
            }
        }

        return 0;
    }

    // Podmienka sa vykona pred kazdou iteraciou
    // 'False' preskoci na telo
    if (statement->type == NODE_WHILE) {
        if (statement->count != 2 || statement->children[0] == NULL || statement->children[1] == NULL ||
            statement->children[1]->type != NODE_BLOCK) {
            return 99;
        }

        unsigned label = ++temporary_id;
        printf("LABEL $while_start_%u\n", label);
        int result = generate_expression(statement->children[0]);

        if (result != 0) {
            return result;
        }

        fputs("POPS LF@tmp1\n", stdout);
        printf("JUMPIFEQ $while_end_%u LF@tmp1 bool@false\n", label);
        result = generate_statement(statement->children[1]);

        if (result != 0) {
            return result;
        }

        printf("JUMP $while_start_%u\n", label);
        printf("LABEL $while_end_%u\n", label);

        return 0;
    }

    // Podmienka vyberie jednu vetvu
    if (statement->type == NODE_IF) {
        if (statement->count != 3 || statement->children[0] == NULL || statement->children[1] == NULL ||
            statement->children[2] == NULL || statement->children[1]->type != NODE_BLOCK ||
            statement->children[2]->type != NODE_BLOCK) {
            return 99;
        }

        unsigned label = ++temporary_id;
        int result = generate_expression(statement->children[0]);
        if (result != 0) {
            return result;
        }

        fputs("POPS LF@tmp1\n", stdout);
        printf("JUMPIFEQ $if_else_%u LF@tmp1 bool@false\n", label);

        result = generate_statement(statement->children[1]);
        if (result != 0) {
            return result;
        }

        printf("JUMP $if_end_%u\n", label);
        printf("LABEL $if_else_%u\n", label);

        result = generate_statement(statement->children[2]);
        if (result != 0) {
            return result;
        }

        printf("LABEL $if_end_%u\n", label);

        return 0;
    }

    // Inicializacia uz deklarovanej premennej
    if (statement->type == NODE_VAR || statement->type == NODE_VAL) {
        if (statement->count != 2 || statement->children[1] == NULL)
            return 99;
        if (generate_expression(statement->children[1]) != 0)
            return 99;
        printf("POPS LF@v%u\n", statement->var_id);
        return 0;
    }
    // Vypocet novej hodnoty a jej ulozenie do cielovej premennej
    if (statement->type == NODE_ASSIGN) {
        if (statement->count != 1 || statement->children[0] == NULL)
            return 99;
        if (generate_expression(statement->children[0]) != 0)
            return 99;
        printf("POPS LF@v%u\n", statement->var_id);
        return 0;
    }

    // Samostatny vyraz a jeho nepouzity vysledok zahodime
    switch (statement->type) {
    case NODE_INT:
    case NODE_DOUBLE:
    case NODE_STRING:
    case NODE_UNIT:
    case NODE_IDENTIFIER:
    case NODE_BINOP:
    case NODE_UNARY_MINUS:
    case NODE_INT2FLOAT:
    case NODE_BOOL:
    case NODE_NOT: {

        int result = generate_expression(statement);

        if (result != 0) {
            return result;
        }

        fputs("POPS LF@tmp1\n", stdout);
        return 0;
    }

    default:
        break;
    }

    if (statement->type != NODE_FUNCALL || statement->value == NULL || statement->count != 1 ||
        statement->children[0] == NULL || statement->children[0]->type != NODE_ARGS) {
        fprintf(stderr, "codegen: unsupported statement\n");
        return 99;
    }

    if (strcmp(statement->value, "readLine") == 0 || strcmp(statement->value, "readInt") == 0 ||
        strcmp(statement->value, "readDouble") == 0 || strcmp(statement->value, "readBoolean") == 0 ||
        strcmp(statement->value, "ord") == 0 ||
        strcmp(statement->value, "chr") == 0 || strcmp(statement->value, "strLength") == 0 ||
        strcmp(statement->value, "toInt") == 0) {
        if (generate_expression(statement) != 0)
            return 99;
        unsigned discarded = 1;
        printf("POPS LF@tmp%u\n", discarded);
        return 0;
    }

    if (strcmp(statement->value, "print") != 0) {
        int result = generate_expression(statement);

        if (result != 0) {
            return result;
        }

        fputs("POPS LF@tmp1\n", stdout);
        return 0;
    }

    const Node *args = statement->children[0];
    for (size_t i = 0; i < args->count; ++i) {
        int result = generate_print_argument(args->children[i]);
        if (result != 0)
            return result;
    }
    return 0;
}

// Prejde podstrom tela a vygeneruje 'DEFVAR' pre kazdu lokalnu deklaraciu
// Zahrna aj premenne vnorenych blokov
// Deklaracie sa vykonaju raz pri vytvoreni ramca
// Inicializacie az na mieste pouzitia
static int generate_variable_declaration(const Node *node) {
    if (node == NULL) {
        return 99;
    }

    if (node->type == NODE_VAR || node->type == NODE_VAL) {
        if (node->var_id == 0) {
            return 99;
        }

        printf("DEFVAR LF@v%u\n", node->var_id);
    }

    for (size_t i = 0; i < node->count; i++) {
        int result = generate_variable_declaration(node->children[i]);

        if (result != 0) {
            return result;
        }
    }

    return ferror(stdout) ? 99 : 0;
}

// Vygeneruje vytvorenie a aktivovanie lokalneho ramca
// Deklaruje pomocne premenne a prevezme parametre zo zasobniku odzadu
// Nakoniec deklaruje lokalne premenne celeho tela
// 'params == NULL' -> ramec hlavnej funkcie bez parametru
static int generate_frame(const Node *params, const Node *body) {
    if (body == NULL) {
        return 99;
    }

    if (params != NULL && params->type != NODE_PARAMS) {
        return 99;
    }

    fputs("CREATEFRAME\n"
          "PUSHFRAME\n",
          stdout);

    for (unsigned i = 1; i <= 5; i++) {
        printf("DEFVAR LF@tmp%u\n", i);
    }

    if (params != NULL) {
        for (size_t i = params->count; i > 0; i--) {
            const Node *param = params->children[i - 1];

            if (param == NULL || param->type != NODE_PARAM || param->var_id == 0) {
                return 99;
            }

            printf("DEFVAR LF@v%u\n", param->var_id);
            printf("POPS LF@v%u\n", param->var_id);
        }
    }

    return generate_variable_declaration(body);
}

// Generuje telo funkcie s ohladom na vyslednu hodnotu
// V bloku spracuje predchadzajuce prikazy bez zachovania ich vysledkov
// Posledny vyraz 'neunitovej' funkcie ponecha na zasobniku ako navratovu hodnotu
// Pri funkcii 'Unit' spracuje aj posledny prikaz bez zachovania jeho vysledku
static int generate_function_body(const Node *body) {
    if (body == NULL) {
        return 99;
    }

    if (body->type == NODE_BLOCK) {
        if (body->count == 0) {
            return 99;
        }

        for (size_t i = 0; i + 1 < body->count; i++) {
            int result = generate_statement(body->children[i]);

            if (result != 0) {
                return result;
            }
        }

        return generate_function_body(body->children[body->count - 1]);
    }

    if (current_return_type == TYPE_UNIT) {
        return generate_statement(body);
    }

    switch (body->type) {
    case NODE_RETURN:
    case NODE_IF:
    case NODE_WHILE:
    case NODE_VAR:
    case NODE_VAL:
    case NODE_ASSIGN:
        return generate_statement(body);

    default:
        return generate_expression(body);
    }
}

// Generuje definiciu pouzivatelskej funkcie
// Nastavi navratovy typ a spolocne navestie pre prikazy 'return'
// Pri 'Unit' vlozi navratovu hodnotu '()' inak ju pripravilo telo funkcie
// Na konci obnovi ramec volajuceho a vykona 'return'
static int generate_function(const Node *function) {
    if (function == NULL || function->type != NODE_FUNDEF || function->value == NULL || function->count != 3 ||
        function->data_type == TYPE_UNKNOWN) {
        return 99;
    }

    const Node *params = function->children[0];
    const Node *body = function->children[2];

    if (params == NULL || params->type != NODE_PARAMS) {
        return 99;
    }

    current_return_type = function->data_type;
    return_label = ++temporary_id;

    printf("LABEL $fn_%s\n", function->value);
    int result = generate_frame(params, body);

    if (result != 0) {
        return result;
    }

    result = generate_function_body(body);

    if (result != 0) {
        return result;
    }

    printf("LABEL $return_%u\n", return_label);

    if (current_return_type == TYPE_UNIT) {
        fputs("PUSHS string@()\n", stdout);
    }

    fputs("POPFRAME\n"
          "RETURN\n",
          stdout);

    return ferror(stdout) ? 99 : 0;
}

// Vstupny bod generovania programu z AST
// Zapise hlavicku IFJcode26 a kod hlavnej funkcie
// Za ukoncenim hlavneho programu vygeneruje definicie ostatnych funkcii
// 0 -> uspech
// chyba -> nenulovy navratovy kod
int generate_code(const Node *program) {
    if (program == NULL || program->type != NODE_PROGRAM)
        return 99;

    generated_program = program;
    const Node *main_function = NULL;
    for (size_t i = 0; i < program->count; ++i) {
        if (program->children[i] != NULL && program->children[i]->type == NODE_MAIN) {
            main_function = program->children[i];
            break;
        }
    }
    if (main_function == NULL || main_function->count < 2 || main_function->children[1] == NULL ||
        main_function->children[1]->type != NODE_BLOCK) {
        return 99;
    }

    const Node *block = main_function->children[1];

    temporary_id = 0;
    return_label = ++temporary_id;
    current_return_type = TYPE_UNIT;
    fputs(".IFJcode26\n", stdout);

    int result = generate_frame(NULL, block);

    if (result != 0) {
        return result;
    }

    for (size_t i = 0; i < block->count; ++i) {
        int result = generate_statement(block->children[i]);
        if (result != 0)
            return result;
    }

    printf("LABEL $return_%u\n", return_label);
    fputs("POPFRAME\n"
          "EXIT int@0\n",
          stdout);

    for (size_t i = 0; i < program->count; i++) {
        const Node *function = program->children[i];

        if (function != NULL && function->type == NODE_FUNDEF) {
            result = generate_function(function);

            if (result != 0) {
                return result;
            }
        }
    }

    return ferror(stdout) ? 99 : 0;
}
