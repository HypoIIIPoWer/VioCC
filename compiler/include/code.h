#ifndef CODE_H_
#define CODE_H_

#include"analyzier.h"
#define CODE_SIZE 2048 // 2048 instructions

typedef struct instruction instruction;

struct instruction{
    int F, L, A;
};

extern instruction code[];

#endif //CODE_H_
