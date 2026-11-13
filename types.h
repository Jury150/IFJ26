#ifndef TYPES_H
#define TYPES_H

//oznacuje typ hodnoty
//samostatne -> pouziva ho AST (ulozene typy pre generator) aj tabulka symbolov
typedef enum {
    TYPE_UNKNOWN,
    TYPE_INT,
    TYPE_DOUBLE,
    TYPE_STRING,
    TYPE_UNIT,
    TYPE_BOOL
} DataType;

#endif
