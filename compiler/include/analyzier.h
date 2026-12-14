#ifndef ANALYZIER_H_
#define ANALYZIER_H_

#include "parser.h"
#include "symboltable.h"

extern int currlevel;

typedef struct{
    Symbol * sym;
    int hash;
    bool is_reused;
} SymbolwithHash;

bool startAnalyzier(bool if_print);
void closeAnalyzier();


SymbolwithHash addSymbol(const char * name, SymbolType type, int level, int magic, int argc);
SymbolwithHash addConstSym(ASTNode * constid, int level, ASTNode * value);
SymbolwithHash addVarSym(ASTNode * varid, int level, int offset);
SymbolwithHash addProcSym(ASTNode * procid, int level, int codeindex, int argc);

void analyzeProg(ASTNode * prog);
void analyzeBlock(ASTNode * block, ASTNode * argv);
void analyzeBody(ASTNode * body);
void analyzeStatement(ASTNode * stmt);
void analyzeAssign(ASTNode * assign);
void analyzeIf(ASTNode * ifstmt);
void analyzeWhile(ASTNode * whistmt);
void analyzeCall(ASTNode * call);
void analyzeRead(ASTNode * read);
void analyzeWrite(ASTNode * write);
void analyzeLexp(ASTNode * lexp);
void analyzeExp(ASTNode * exp);
void analyzeTerm(ASTNode * term);
void analyzeFactor(ASTNode * factor);

#endif //ANALYZIER_H_
