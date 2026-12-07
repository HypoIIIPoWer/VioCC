#include"symboltable.h"

Symbol * HeavenOfSymbol[HASH_SIZE] = {0};

Symbol * new_symbol(){
    Symbol * newaddr = (Symbol*)arenaMalloc(sizeof(Symbol));
    newaddr->type = SYMBOL_DEFAULT;
    newaddr->next = NULL;
    return newaddr;
}

Jumper * new_jumper(){
    Jumper * newjumper = (Jumper*)arenaMalloc(sizeof(Jumper));
    newjumper->carrier = NULL;
    newjumper->next = NULL;
    return newjumper;
}

size_t hash(const char * s){ //some hacky action but not my creation
    size_t h = 5381;
    while(*s) h = h * 33 + (size_t)*s++;
    return h;
}

char addSymbol(const char * name, SymbolType type, int level, int magic, Jumper * jumper){
    Symbol * sym = new_symbol();
    strcpy(sym->name, name);
    sym->type = type;
    sym->level = level;
    sym->magic = magic;
    char houseinheaven = (char)hash(name);
    sym->next = HeavenOfSymbol[houseinheaven];
    HeavenOfSymbol[houseinheaven]->next = sym;
    if(jumper){
        jumper->carrier = sym;
        jumper->next = new_jumper();
    }else{
        jumper = new_jumper();
        jumper->carrier = sym;
        jumper->next = new_jumper();
    }
    return houseinheaven;
}

void stepOutScope(Jumper * witness){
    while(witness){
        witness->carrier = witness->carrier->next;
        witness = witness->next;
    }
}

Symbol * findSymbol(const char * name){
    char h = (char)hash(name);
    if(!HeavenOfSymbol[h])  return NULL;
    Symbol * p = HeavenOfSymbol[h];
    while(strcmp(name, p->name) != 0 && p) p = p->next;
    return p;
}



















