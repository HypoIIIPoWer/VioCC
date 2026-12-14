#include"interpreter.h"
#include"arena.h" 


//initialize virtual machine
static int mac_stack[STACK_SIZE] = {0}; //4096ints
static instruction mac_I = {0};
static int mac_T = -1;
static int mac_B = 0;
static int mac_P = 0;

bool startInterpreter(){
    mac_stack[0] = 0;
    mac_stack[1] = 0;
    mac_stack[2] = 0;
    mac_T = 2;
    do{
        mac_I = code[mac_P];
        mac_P++;
        switch (mac_I.F){
            case INS_LIT : dmLit(mac_I.L, mac_I.A); break;
            case INS_OPR : dmOpr(mac_I.L, mac_I.A); break;
            case INS_LOD : dmLod(mac_I.L, mac_I.A); break;
            case INS_STO : dmSto(mac_I.L, mac_I.A); break;
            case INS_CAL : dmCal(mac_I.L, mac_I.A); break;
            case INS_INT : dmInt(mac_I.L, mac_I.A); break;
            case INS_JMP : dmJmp(mac_I.L, mac_I.A); break;
            case INS_JPC : dmJpc(mac_I.L, mac_I.A); break;
            case INS_RED : dmRed(mac_I.L, mac_I.A); break;
            case INS_WRT : dmWrt(mac_I.L, mac_I.A); break;
            default: printf("WHAT THE HELL IS THIS INSTRUCTION!!!\n%d\n%d\n%d\n", mac_I.F, mac_I.L, mac_I.A); return false; break;
        }
    }while(mac_P != 0);

    closeInterpreter();
    return true;
}

void closeInterpreter(){
    freeArena();
    printf("interpreter end\n");
}

static bool is_empty(int temp){
    if(temp < 0){
        printf("virtual machine stack is empty!\n");
        return true;
    }
    return false;
}

static bool is_overflow(int temp){
    if(temp >= STACK_SIZE){
        printf("virtual machine stack is overflow!\n");
        return true;
    }
    return false;
}

void dmLit(int L, int A){
    if(is_overflow(mac_T + 1))  return;
    
    mac_stack[++mac_T] = A;
}

void dmOpr(int L, int A){
    if(A == OPRATE_RETURN){
        if(mac_B == 0){ // if B = 0 and wanna return means program ends
            printf("program end!\n");
            mac_P = 0;
            return;
        }
        mac_P = mac_stack[mac_B];
        mac_T = mac_B - 1;
        mac_B = mac_stack[mac_B + 1];
        return;
    }

//----------------------------------one parameter operation
    if(is_empty(mac_T - 1)) return; 

    if(A == OPRATE_NEGATIVE){
        mac_stack[mac_T] = -mac_stack[mac_T];
        return;
    }


//----------------------------------two parameter operation
    if(is_empty(mac_T - 2)) return;
    
    switch (A) { 
        case OPRATE_PLUS:
            mac_stack[mac_T - 1] = mac_stack[mac_T] + mac_stack[mac_T - 1];
            break;
        case OPRATE_MINUS:
            mac_stack[mac_T - 1] = mac_stack[mac_T - 1] - mac_stack[mac_T];
            break;
        case OPRATE_MUTIPLY:
            mac_stack[mac_T - 1] = mac_stack[mac_T] * mac_stack[mac_T - 1];
            break;
        case OPRATE_DIVIDE:
            mac_stack[mac_T - 1] = mac_stack[mac_T - 1] / mac_stack[mac_T];
            break;
        case OPRATE_EQUAL:
            mac_stack[mac_T - 1] = (mac_stack[mac_T - 1] == mac_stack[mac_T]);
            break;
        case OPRATE_UNEQUAL:
            mac_stack[mac_T - 1] = (mac_stack[mac_T - 1] != mac_stack[mac_T]);
            break;
        case OPRATE_LESS:
            mac_stack[mac_T - 1] = (mac_stack[mac_T - 1] < mac_stack[mac_T]);
            break;
        case OPRATE_GREATER_EQUAL:
            mac_stack[mac_T - 1] = (mac_stack[mac_T - 1] >= mac_stack[mac_T]);
            break;
        case OPRATE_GREATER:
            mac_stack[mac_T - 1] = (mac_stack[mac_T - 1] > mac_stack[mac_T]);
            break;
        case OPRATE_LESS_EQUAL:
            mac_stack[mac_T - 1] = (mac_stack[mac_T - 1] <= mac_stack[mac_T]);
            break;
        default:
            printf("WHAT THE HELL IS THIS OPREATION!!!\n");
            return;
            break;
    }
    mac_T--;
}

void dmLod(int L, int A){   
    if(is_overflow(mac_T + 1))  return;
    int addr = mac_B;
    for(int i = 0; i < L; i++){
        addr = mac_stack[addr + 2];
    }
    mac_stack[++mac_T] = mac_stack[addr + A];
}

void dmSto(int L, int A){
    if(is_empty(mac_T - 1)) return;
    int addr = mac_B;
    for(int i = 0; i < L; i++){
        addr = mac_stack[addr + 2];
    }
    mac_stack[addr + A] = mac_stack[mac_T--];
}

void dmCal(int L, int A){
    int argc = mac_stack[mac_T--];         // pop argc

    int newB = mac_T - argc - 2;           // go back to RA that was reserved

    mac_stack[newB + 0] = mac_P;           // RA
    mac_stack[newB + 1] = mac_B;           // DL
    int addr = mac_B;
    for(int i = 0; i < L; i++)  addr = mac_stack[addr + 2];        // SL
    mac_stack[newB + 2] = addr;

    mac_B = newB;
    mac_P = A;
    mac_T = newB + 2 + argc;
}

void dmInt(int L, int A){
    if(is_overflow(mac_T + A)) return;
    mac_T += A;
}

void dmJmp(int L, int A){
    mac_P = A;
}

void dmJpc(int L, int A){
    if(is_empty(mac_T)) return;
    if(!mac_stack[mac_T]){
        mac_P = A;
    }
    mac_T--;
}

void dmRed(int L, int A){
    if(is_overflow(mac_T + 1)) return;
    int temp;
    int addr = mac_B;
    scanf("%d", &temp);
    for(int i = 0; i < L; i++){
        addr = mac_stack[addr + 2];
    }
    mac_stack[addr + A] = temp;
}

void dmWrt(int L, int A){
    if(is_empty(mac_T)) return;
    printf("%d\n", mac_stack[mac_T--]);
}
