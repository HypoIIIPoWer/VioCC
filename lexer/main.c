#include"parser.h"

const char * filename = NULL;

int main(int argc, char *argv[]){
    filename = argv[1];
    startParser();
    return 0;
}