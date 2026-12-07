#ifndef ANALYZIER_H_
#define ANALYZIER_H_

#include"parser.h"
#include"code.h" //write in memory
#include"symboltable.h"

typedef enum{
    SYMBOL_CONST,
    SYMBOL_VAR,
    SYMBOL_PROC
} SymbolType;

typedef struct{
    char name[32];
    SymbolType type;
    int level;
    int addr;
    int valur;
    int argcount;
} Symbol;

#endif //ANALYZIER_H_
