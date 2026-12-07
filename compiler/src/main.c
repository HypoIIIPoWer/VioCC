#define PRINT_AST_
#include"analyzier.h"
#include"interpreter.h"

const char * filename = NULL;


int main(int argc, char *argv[]){
    filename = argv[1];
    if(argv[2] != NULL && strcmp(argv[2], "-p") == 0){
    startParser(true);
    }else{
        startParser(false);
    }
    
    freeArena();
    return 0;
}
