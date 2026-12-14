#define PRINT_AST_
#include"genarator.h"
#include"interpreter.h"

const char * filename = NULL;


int main(int argc, char *argv[]){
    filename = argv[1];
    if(argv[2] != NULL && strcmp(argv[2], "-p") == 0){
        startGenarator(true);
    }else{
        startGenarator(false);
    }
    startInterpreter(); 
    printf("%d\n", codeLen);
    return 0;
}
