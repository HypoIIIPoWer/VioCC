#include"symboltable.h"

Symbol * HeavenOfSymbol[HASH_SIZE] = {0};

Symbol * new_symbol(){
    Symbol * newaddr = (Symbol*)arenaMalloc(sizeof(Symbol));
    newaddr->type = SYMBOL_DEFAULT;
    newaddr->next = NULL;
    return newaddr;
}


int hash(const char * s){ //some hacky action but not my creation
    size_t h = 5381;
    while(*s) h = h * 33 + (size_t)*s++;
    return (int)(h % HASH_SIZE);
}

void stepOutScope(int * checkoutlist, int n){
    for(int i = n - 1; i >= 0; i--){
        int h = checkoutlist[i];
        if(HeavenOfSymbol[h])
            HeavenOfSymbol[h] = HeavenOfSymbol[h]->next;    //head insert 
    }
}

Symbol * findSymbol(const char * name){
    if(!name) return NULL;
    int h = hash(name);
    for(Symbol * p = HeavenOfSymbol[h]; p; p = p->next)
        if(strcmp(name, p->name) == 0) return p;
    return NULL;
}



















