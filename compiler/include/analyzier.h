#ifndef ANALYZIER_H_
#define ANALYZIER_H_

#include"parser.h"
#include"symboltable.h"

bool startAnalyzier(bool if_print);
void closeAnalyzier();

void analyzeNode(ASTNode * node);
void analyzeBlock(ASTNode * block, int startOffset);
void analyzeCall(ASTNode * call);
void analyzeFactorId(ASTNode * factorid);
void analyzeAssign(ASTNode * assign);

#endif //ANALYZIER_H_
