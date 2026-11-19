#include "codegen.h"

#include <stdio.h>
#include <stdlib.h>

static unsigned temporary_id;

static void generate_escaped_string(const char *text)
{
    for (const unsigned char *p = (const unsigned char *)text; *p; ++p) {
        if (*p <= 32 || *p >= 127 || *p == '#' || *p == '\\') {
            printf("\\%03u", (unsigned)*p);
        } else {
            putchar(*p);
        }
    }
}

static void generate_string(const char *text)
{
    fputs("WRITE string@", stdout);
    generate_escaped_string(text);
    putchar('\n');
}

static int generate_push_string(const char *text)
{
    fputs("PUSHS string@", stdout);
    generate_escaped_string(text);
    putchar('\n');
    return ferror(stdout) ? 99 : 0;
}

static int generate_expression(const Node *expression)
{
    if (expression == NULL) return 99;

    switch (expression->type) {
        case NODE_INT:
            printf("PUSHS int@%s\n", expression->value);
            return 0;
        case NODE_DOUBLE: {
            char *end = NULL;
            double value = strtod(expression->value, &end);
            if (end == expression->value || *end != '\0') return 99;
            printf("PUSHS float@%a\n", value);
            return 0;
        }
        case NODE_STRING:
            return generate_push_string(expression->value ? expression->value : "");
        case NODE_UNIT:
            fputs("PUSHS string@()\n", stdout);
            return 0;
        case NODE_IDENTIFIER:
            printf("PUSHS GF@v%u\n", expression->var_id);
            return 0;
        case NODE_FUNCALL: {
            const char *target_type = NULL;
            if (expression->value != NULL &&
                strcmp(expression->value, "readLine") == 0) {
                target_type = "string";
            } else if (expression->value != NULL &&
                       strcmp(expression->value, "readInt") == 0) {
                target_type = "int";
            } else if (expression->value != NULL &&
                       strcmp(expression->value, "readDouble") == 0) {
                target_type = "float";
            }
            if (target_type == NULL ||
                expression->count != 1 || expression->children[0] == NULL ||
                expression->children[0]->type != NODE_ARGS ||
                expression->children[0]->count != 0) {
                fprintf(stderr, "codegen: unsupported input function call\n");
                return 99;
            }
            unsigned result = ++temporary_id;
            printf("DEFVAR GF@tmp%u\n", result);
            printf("READ GF@tmp%u %s\n", result, target_type);
            printf("PUSHS GF@tmp%u\n", result);
            return 0;
        }
        case NODE_INT2FLOAT:
            if (expression->count != 1) return 99;
            if (generate_expression(expression->children[0]) != 0) return 99;
            fputs("INT2FLOATS\n", stdout);
            return 0;
        case NODE_UNARY_MINUS:
            if (expression->count != 1) return 99;
            if (expression->data_type == TYPE_DOUBLE) {
                fputs("PUSHS float@0x0p+0\n", stdout);
            } else {
                fputs("PUSHS int@0\n", stdout);
            }
            if (generate_expression(expression->children[0]) != 0) return 99;
            fputs("SUBS\n", stdout);
            return 0;
        case NODE_BINOP: {
            if (expression->count != 2 || expression->value == NULL) return 99;
            if (generate_expression(expression->children[0]) != 0 ||
                generate_expression(expression->children[1]) != 0) return 99;

            if (strcmp(expression->value, "+") == 0 &&
                expression->data_type == TYPE_STRING) {
                unsigned right = ++temporary_id;
                unsigned left = ++temporary_id;
                unsigned result = ++temporary_id;
                printf("DEFVAR GF@tmp%u\n", right);
                printf("DEFVAR GF@tmp%u\n", left);
                printf("DEFVAR GF@tmp%u\n", result);
                printf("POPS GF@tmp%u\n", right);
                printf("POPS GF@tmp%u\n", left);
                printf("CONCAT GF@tmp%u GF@tmp%u GF@tmp%u\n", result, left, right);
                printf("PUSHS GF@tmp%u\n", result);
                return 0;
            }

            if (strcmp(expression->value, "+") == 0) fputs("ADDS\n", stdout);
            else if (strcmp(expression->value, "-") == 0) fputs("SUBS\n", stdout);
            else if (strcmp(expression->value, "*") == 0) fputs("MULS\n", stdout);
            else if (strcmp(expression->value, "/") == 0) {
                fputs(expression->data_type == TYPE_INT ? "IDIVS\n" : "DIVS\n", stdout);
            } else if (strcmp(expression->value, "<") == 0) fputs("LTS\n", stdout);
            else if (strcmp(expression->value, ">") == 0) fputs("GTS\n", stdout);
            else if (strcmp(expression->value, "==") == 0) fputs("EQS\n", stdout);
            else if (strcmp(expression->value, "<=") == 0) fputs("GTS\nNOTS\n", stdout);
            else if (strcmp(expression->value, ">=") == 0) fputs("LTS\nNOTS\n", stdout);
            else if (strcmp(expression->value, "!=") == 0) fputs("EQS\nNOTS\n", stdout);
            else return 99;
            return 0;
        }
        default:
            fprintf(stderr, "codegen: expression %s is not supported yet\n",
                    node_type_name(expression->type));
            return 99;
    }
}

static bool expression_supported(const Node *expression)
{
    if (expression == NULL) return false;
    switch (expression->type) {
        case NODE_INT: case NODE_DOUBLE: case NODE_STRING: case NODE_UNIT:
        case NODE_IDENTIFIER:
            return true;
        case NODE_UNARY_MINUS: case NODE_INT2FLOAT:
            return expression->count == 1 && expression_supported(expression->children[0]);
        case NODE_BINOP:
            return expression->count == 2 && expression_supported(expression->children[0]) &&
                   expression_supported(expression->children[1]);
        case NODE_FUNCALL:
            return expression->value != NULL &&
                   (strcmp(expression->value, "readLine") == 0 ||
                    strcmp(expression->value, "readInt") == 0 ||
                    strcmp(expression->value, "readDouble") == 0) &&
                   expression->count == 1 && expression->children[0] != NULL &&
                   expression->children[0]->type == NODE_ARGS &&
                   expression->children[0]->count == 0;
        default:
            return false;
    }
}

static int generate_print_argument(const Node *arg)
{
    if (arg == NULL) return 99;

    switch (arg->type) {
        case NODE_INT:
            printf("WRITE int@%s\n", arg->value);
            return 0;
        case NODE_DOUBLE: {
            char *end = NULL;
            double value = strtod(arg->value, &end);
            if (end == arg->value || *end != '\0') return 99;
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
            printf("WRITE GF@v%u\n", arg->var_id);
            return 0;
        default:
            if (!expression_supported(arg)) {
                fprintf(stderr,
                        "codegen: print argument type %s is not supported yet\n",
                        node_type_name(arg->type));
                return 99;
            }
            if (generate_expression(arg) != 0) return 99;
            {
                unsigned result = ++temporary_id;
                printf("DEFVAR GF@tmp%u\n", result);
                printf("POPS GF@tmp%u\n", result);
                printf("WRITE GF@tmp%u\n", result);
            }
            return 0;
    }
}

static int generate_statement(const Node *statement)
{
    if (statement == NULL) return 99;

    if (statement->type == NODE_VAR || statement->type == NODE_VAL) {
        if (statement->count != 2 || statement->children[1] == NULL) return 99;
        printf("DEFVAR GF@v%u\n", statement->var_id);
        if (generate_expression(statement->children[1]) != 0) return 99;
        printf("POPS GF@v%u\n", statement->var_id);
        return 0;
    }
    if (statement->type == NODE_ASSIGN) {
        if (statement->count != 1 || statement->children[0] == NULL) return 99;
        if (generate_expression(statement->children[0]) != 0) return 99;
        printf("POPS GF@v%u\n", statement->var_id);
        return 0;
    }

    if (statement->type != NODE_FUNCALL || statement->value == NULL ||
        statement->count != 1 || statement->children[0] == NULL ||
        statement->children[0]->type != NODE_ARGS) {
        fprintf(stderr, "codegen: unsupported statement\n");
        return 99;
    }

    if (strcmp(statement->value, "readLine") == 0 ||
        strcmp(statement->value, "readInt") == 0 ||
        strcmp(statement->value, "readDouble") == 0) {
        if (generate_expression(statement) != 0) return 99;
        unsigned discarded = ++temporary_id;
        printf("DEFVAR GF@tmp%u\n", discarded);
        printf("POPS GF@tmp%u\n", discarded);
        return 0;
    }

    if (strcmp(statement->value, "print") != 0) {
        fprintf(stderr, "codegen: function '%s' is not supported yet\n",
                statement->value);
        return 99;
    }

    const Node *args = statement->children[0];
    for (size_t i = 0; i < args->count; ++i) {
        int result = generate_print_argument(args->children[i]);
        if (result != 0) return result;
    }
    return 0;
}

int generate_code(const Node *program)
{
    if (program == NULL || program->type != NODE_PROGRAM) return 99;

    const Node *main_function = NULL;
    for (size_t i = 0; i < program->count; ++i) {
        if (program->children[i] != NULL &&
            program->children[i]->type == NODE_MAIN) {
            main_function = program->children[i];
            break;
        }
    }
    if (main_function == NULL || main_function->count < 2 ||
        main_function->children[1] == NULL ||
        main_function->children[1]->type != NODE_BLOCK) {
        return 99;
    }

    const Node *block = main_function->children[1];
    for (size_t i = 0; i < block->count; ++i) {
        const Node *statement = block->children[i];
        if (statement == NULL) return 99;
        if (statement->type == NODE_VAR || statement->type == NODE_VAL) {
            if (statement->count != 2 || !expression_supported(statement->children[1])) {
                fprintf(stderr, "codegen: unsupported initializer expression\n");
                return 99;
            }
            continue;
        }
        if (statement->type == NODE_ASSIGN) {
            if (statement->count != 1 || !expression_supported(statement->children[0])) {
                fprintf(stderr, "codegen: unsupported assignment expression\n");
                return 99;
            }
            continue;
        }
        if (statement->type != NODE_FUNCALL || statement->value == NULL ||
            (strcmp(statement->value, "print") != 0 &&
             strcmp(statement->value, "readLine") != 0 &&
             strcmp(statement->value, "readInt") != 0 &&
             strcmp(statement->value, "readDouble") != 0) || statement->count != 1 ||
            statement->children[0] == NULL || statement->children[0]->type != NODE_ARGS) {
            fprintf(stderr, "codegen: unsupported function call in main\n");
            return 99;
        }
        const Node *args = statement->children[0];
        if (strcmp(statement->value, "readLine") == 0 ||
            strcmp(statement->value, "readInt") == 0 ||
            strcmp(statement->value, "readDouble") == 0) {
            if (args->count != 0) {
                fprintf(stderr, "codegen: input function takes no arguments\n");
                return 99;
            }
            continue;
        }
        for (size_t j = 0; j < args->count; ++j) {
            const Node *arg = args->children[j];
            if (arg == NULL || !expression_supported(arg)) {
                fprintf(stderr, "codegen: unsupported print argument\n");
                return 99;
            }
        }
    }

    temporary_id = 0;
    fputs(".IFJcode26\n", stdout);
    for (size_t i = 0; i < block->count; ++i) {
        int result = generate_statement(block->children[i]);
        if (result != 0) return result;
    }
    return ferror(stdout) ? 99 : 0;
}
