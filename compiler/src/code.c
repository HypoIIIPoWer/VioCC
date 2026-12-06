#include"code.h"

instruction code[CODE_SIZE] = {0};

instruction new_instruction(int F, int L, int A){
    instruction new_instruction = {0};
    new_instruction.F = F;
    new_instruction.L = L;
    new_instruction.A = A;
    return new_instruction;
}


