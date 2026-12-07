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
    NODE_DEFAULT = 0,
    PROG, BLOCK, CONDECL, CONST, VARDECL, PROC, BODY, STATEMENT,
    STATEMENT_ASSIGN, STATEMENT_IF, STATEMENT_WHILE, STATEMENT_CALL, STATEMENT_BODY, STATEMENT_READ,STATEMENT_WRITE,
    LEXP, EXP, TERM, FACTOR,
    IF, WHILE, CALL, READ, WRITE, ODD, 
    LOP, AOP, MOP, 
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
extern FILE * fast;
extern size_t depth;



void * arenaMalloc(int n); //bytes
void resetArena();
void freeArena();


ASTNode * newASTNode();


void movePeeker();
bool skipToken(); // if skipped at least one token , return true , else return false
void synchronize();
bool isSyncPoint();
bool isStatementStart();
bool isTerminal(const ASTNode * node);


bool new_parser();
void startParser();
void closeParser();


bool checkCurrentToken(Token_Type type,const char * s);
bool checkNextToken(Token_Type type, const char * s);
ASTNode * wrapCurrentTerminalNode(NodeKind kind);

bool expect(Token_Type type, const char * s);  // s == NULL means any
bool need(Token_Type type, const char * s);    // error and eat one token
bool deserve(Token_Type type, const char * s); // error and synchronize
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

void printASTtree(const ASTNode * node);


#endif // PARSER_H_
