#ifndef INTERPRETER_H_
#define INTERPRETER_H_

#include"config.h"
#include"code.h" // read out memory

bool startInterpreter();
void closeInterpreter();

//destination machine code implementing functions
void dmLit(int l, int a);
void dmOpr(int l, int a);
void dmLod(int l, int a);
void dmSto(int l, int a);
void dmCal(int l, int a);
void dmInt(int l, int a);
void dmJmp(int l, int a);
void dmJpc(int l, int a);
void dmRed(int l, int a);
void dmWrt(int l, int a);


#endif //INTERPRETER_H_
