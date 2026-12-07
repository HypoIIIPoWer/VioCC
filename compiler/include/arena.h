#ifndef ARENA_H_
#define ARENA_H_

#include "config.h"

typedef struct chunk chunk;
typedef struct Arena Arena;

struct chunk{
    chunk * next;
    size_t  used;
    char    data[];
};

struct Arena{
    size_t  chunknum;
    chunk * fisrt;
};

extern Arena * arena;
extern chunk * chunkptr;

void * arenaMalloc(int n); //bytes
void resetArena();
void freeArena();

#endif //ARENA_H_
