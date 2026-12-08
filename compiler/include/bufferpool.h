#ifndef BUFFERPOOL_H_
#define BUFFERPOOL_H_

#include"config.h"

extern const char * filename;
extern FILE * fp;
extern FILE * fo;
extern char * buf;
extern char pcnt;

void panic(); // kill program in panic

bool new_buf();
bool getPage();
void closeBuf();


static inline char getPcnt() { pcnt = (pcnt == 0) ? 1 : 0;    return pcnt;}


#endif //BUFFERPOOL_H_
