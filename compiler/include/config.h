#ifndef CONFIG_H_
#define CONFIG_H_

#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#define PRINT_AST_  //added by pi agent

// on stack if not mentioned
#define PAGE_SIZE       4096     //bytes
#define PAGE_NUM        2        //pages
#define CHUNK_SIZE      65536    //bytes (chunk numbers will auto increase) on heap
#define CODE_SIZE       1024     //instructions
#define STACK_SIZE      4096     //ints 
#define SYMTABLE_SIZE   211      //symbols
#define HASH_SIZE       211      //equal to SYMTABLE_SIZE

typedef enum {
    false,
    true
} bool;

#endif //CONFIG_H_
