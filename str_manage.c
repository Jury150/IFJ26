/**
 * @brief Subor pre ukladanie textoveho obsahu tokenu
 * @authors Tym xplaskj00
 */


#include "str_manage.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Inicializacia pola znakov
int strInit(String *s) {
    s->str = malloc(sizeof(char));
    if (s->str == NULL) {
        fprintf(stderr, "Malloc error.\n");
        return 1;
    }

    s->str[0] = '\0';
    s->length = 0;

    return 0;
}

// Pridanie znaku do pola znakov
int strAddChar(String *s, char c) {
    if (s->length == INT_MAX) {
        return 1;
    }
    char *resized = realloc(s->str, ((size_t)s->length + 2) * sizeof(char));
    if (resized == NULL) {
        fprintf(stderr, "Malloc error.\n");
        return 1;
    }
    s->str = resized;

    s->str[s->length] = c;
    s->length++;
    s->str[s->length] = '\0';

    return 0;
}

// Porovnanie ulozeneho pola znakov s retazcom
int strCompare(String *s, char *c) { return strcmp(s->str, c); }

// Vycistenie pola znakov
void strClear(String *s) {
    s->length = 0;
    s->str[0] = '\0';
}

// Uvolnienie pola znakov
void strFree(String *s) {
    free(s->str);
    s->str = NULL;
    s->length = 0;
}
