#ifndef CODE_H_
#define CODE_H_

#include"config.h" 

#define CODE_SIZE 2048 // 2048 instructions

typedef struct instruction instruction;

struct instruction{
    int F, L, A;
};

typedef enum{
    INS_LIT = 0,
    INS_OPR,
    INS_LOD,
    INS_STO,
    INS_CAL,
    INS_INT,
    INS_JMP,
    INS_JPC,
    INS_RED,
    INS_WRT
} DESTMAC_INSTRUCTION;

typedef enum{
    OPRATE_RETURN = 0,
    OPRATE_NEGATIVE,
    OPRATE_PLUS,
    OPRATE_MINUS,
    OPRATE_MUTIPLY,
    OPRATE_DIVIDE,
    OPRATE_EQUAL,
    OPRATE_UNEQUAL,
    OPRATE_LESS,
    OPRATE_GREATER_EQUAL,
    OPRATE_GREATER,
    OPRATE_LESS_EQUAL
} INS_OPR_TYPE;

extern instruction code[];

instruction new_instruction(int F, int L, int A);

#endif //CODE_H_
