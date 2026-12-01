#ifndef INTERPRETER_H_
#define INTERPRETER_H_

#include"code.h" // read out memory
#define STACK_SIZE 4096

typedef enum InsType{
    LIT, OPR, LOD, STO, CAL, INT, JMP, JPC, RED, WRT
};

extern char STACK[];

bool startInterpreter();
void closeInterpreter();



#endif //INTERPRETER_H_
