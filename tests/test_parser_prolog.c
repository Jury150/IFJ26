#include "../parser.h"
#include "test_utils.h"

#include <stdio.h>
#include <string.h>

static TestResult check_prolog(const char *name, const char *source,
                               int expected_result, Token expected_next_token,
                               const char *expected_attribute) {
    FILE *input = tmpfile();
    if (input == NULL) {
        perror("tmpfile");
        return (TestResult){name, false, "Cannot create temporary input"};
    }

    if (fputs(source, input) == EOF) {
        perror("writing test input");
        fclose(input);
        return (TestResult){name, false, "Cannot write temporary input"};
    }
    rewind(input);

    Scanner scanner;
    scanner_init(&scanner, input);

    Parser parser = {0};
    if (strInit(&parser.token_attribute) != 0) {
        fclose(input);
        return (TestResult){name, false, "Cannot initialize token attribute"};
    }

    int result = parser_init(&parser, &scanner, &parser.token_attribute);
    if (result == 0) {
        result = parse_prolog(&parser);
    }

    int failed = result != expected_result;
    if (!failed && expected_result == 0) {
        failed = parser.current_token != expected_next_token;
    }
    if (!failed && expected_attribute != NULL) {
        failed = strcmp(parser.token_attribute.str, expected_attribute) != 0;
    }

    strFree(&parser.token_attribute);
    fclose(input);
    return (TestResult){
        name,
        !failed,
        failed ? "Unexpected parser result" : "OK"
    };
}

int main(void) {
    TestResult results[] = {
        check_prolog("Accepts whitespace in prolog", " import\tifj26 . *\nnext", 0,
                     T_IDENTIFICATOR, "next"),
        check_prolog("Accepts EOF after prolog", "import ifj26.*", 0, T_EOF, ""),
        check_prolog("Rejects another library", "import another.*\n", 2, T_ERROR, NULL)
    };

    return print_test_results("Parser: prolog", results,
                              sizeof(results) / sizeof(results[0]));
}
