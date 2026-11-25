#ifndef PARSER_H_
#define PARSER_H_

#include"lexer.h"
#define CHUNK_SIZE 65536

typedef struct chunk chunk;
typedef struct ASTNode ASTNode;
typedef struct Arena Arena;

typedef enum{
    ERROR = -2,
    WARN = -1,
    DEFAULT = 0,
    PROG, BLOCK, CONDECL, CONST, VARDECL, PROC, BODY, STATEMENT, 
    IF, WHILE, CALL, READ, WRITE, ODD, 
    LOP, BINOP, 
    FACTOR_ID, FACTOR_INTEGER
} NodeKind;

struct chunk{
    chunk * next;
    size_t  used;
    char    data[];
};

struct Arena{
    size_t  chunknum;
    chunk * fisrt;
};

struct ASTNode{
    NodeKind  kind;
    token     tok;
    ASTNode * childs[4];
    ASTNode * brother;
};

extern token peeker[2];
extern size_t currpeeker;
extern size_t nextpeeker;
extern Arena * arena;
extern chunk * chunkptr;



void * arenaMalloc(int n); //bytes
void resetArena();
void freeArena();


ASTNode * newASTNode();


void movePeeker();
bool skipToken(); // if skipped at least one token , return true , else return false
void synchronize();
bool isSyncPoint();
bool isStatementStart();


bool new_parser();
void startParser();
void closeParser();


bool checkCurrentToken(Token_Type type,const char * s);
bool checkNextToken(Token_Type type, const char * s);


bool expect(token tok);  // warn and won't eat token
bool need(token tok);    // error and eat one token
bool deserve(token tok); // error and synchronize
bool love(token tok);    // if can't get token kill program in panic
//i won't implement love in this program

ASTNode * parseProg();
ASTNode * parseBlock();
ASTNode * parseCondcel();
ASTNode * parseConst();
ASTNode * parseVardecl();
ASTNode * parseProc();
ASTNode * parseBody(); 
ASTNode * parseStatement();
ASTNode * parseLexp();
ASTNode * parseExp();
ASTNode * parseTerm();
ASTNode * parseFactor();
ASTNode * parseLop();
ASTNode * parseAop();
ASTNode * parseMop();
ASTNode * parseId();
ASTNode * parseInteger();

void printASTtree(ASTNode * node);


#endif // PARSER_H_