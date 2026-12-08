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

struct Symbol{
    char name[32];
    SymbolType type;
    int level;
    int magic; // addr of var and proc, value of const
    int argc;  // number of arguments of procedure, -1 if not a procedure
    Symbol * next;
};


extern Symbol * HeavenOfSymbol[];
extern int currlevel;

Symbol * new_symbol();
size_t hash(const char * s);
char addSymbol(const char * name, SymbolType type, int level, int magic, int argc);
void stepOutScope(int * checkoutlist, int n);
Symbol * findSymbol(const char * name);

#endif // SYMBOLTABLE_H_
