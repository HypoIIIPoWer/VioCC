#ifndef SYMBOLTABLE_H_
#define SYMBOLTABLE_H_

#include "config.h"
#include "arena.h"

typedef enum{
    SYMBOL_DEFAULT = 0,
    SYMBOL_CONST = 1,
    SYMBOL_VAR,
    SYMBOL_PROC
} SymbolType;

typedef struct Symbol Symbol;
typedef struct Jumper Jumper;

struct Symbol{
    char name[32];
    SymbolType type;
    int level;
    int magic; // addr of var, value of const, number of arguments of procedure
    Symbol * next;
};

struct Jumper{
    Symbol * carrier;
    Jumper * next;
};

extern Symbol * HeavenOfSymbol[];

Symbol * new_symbol();
Jumper * new_jumper();
size_t hash(const char * s);
char addSymbol(const char * name, SymbolType type, int level, int magic, Jumper * jumper);
void stepOutScope(Jumper * witness);
Symbol * findSymbol(const char * name);

#endif // SYMBOLTABLE_H_
