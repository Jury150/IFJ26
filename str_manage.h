
#ifndef STR_MANAGE_H
#define STR_MANAGE_H

typedef struct {
    char *str;
    int length;
} String;

int strInit(String *);
int strAddChar(String *, char);
int strCompare(String *s, char *c);
void strClear(String *);
void strFree(String *);

#endif
