#ifndef GENARATOR_H_
#define GENARATOR_H_

#include "analyzier.h"
#include "code.h"

extern size_t currentLevel;
extern size_t codeLen;

bool startGenarator(bool if_print);
void closeGenarator();

int opcodeOf(const char * op);
int countLocals(ASTNode *block);

void genExpr(ASTNode *exp);
void genTerm(ASTNode *term);
void genFactor(ASTNode *factor);
void genLexp(ASTNode *lexp);
void genStatement(ASTNode *stmt);
void genBody(ASTNode *body);
void genProc(ASTNode *proc);

#endif // GENARATOR_H_
