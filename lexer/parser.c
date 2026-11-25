#include"parser.h"

token peeker[2] = {0};
size_t currpeeker = 0;
size_t nextpeeker = 1;
Arena * arena = NULL;
chunk * chunkptr = NULL;





bool new_parser(){
    startLexer(false); //start without close
    if(!resetLexer()){
        printf("can't reset lexer!!!\n");
        return false;
    }
    peeker[0] = getToken();
    peeker[1] = getToken(); // well , don't give me a fucking shit program with less than 2 tokens ok?

    arena = (Arena*)malloc(sizeof(Arena));
    arena->chunknum = 1;
    arena->fisrt = (chunk*)malloc(sizeof(chunk) + CHUNK_SIZE);
    memset(arena->fisrt, 0, sizeof(chunk) + CHUNK_SIZE);
    chunkptr = arena->fisrt;
    chunkptr->next = NULL;
    chunkptr->used = 0;

    return true;
}

void * arenaMalloc(int n){
    n = (n + 7) & ~(size_t)7;   // n round up to the nearest multiple of 8

    if(chunkptr->used + n >= CHUNK_SIZE){
        chunkptr->next = (chunk*)malloc(sizeof(chunk) + CHUNK_SIZE);
        memset(chunkptr->next, 0, sizeof(chunk) + CHUNK_SIZE);
        arena->chunknum++;
        chunkptr = chunkptr->next;
        chunkptr->used = 0;
        chunkptr->next = NULL;
    }   //if size overflow chunk , malloc another

    char * p = chunkptr->data + chunkptr->used;
    chunkptr->used += n;
    chunkptr->used = (chunkptr->used + 7) & ~(size_t)7;
    return p;
}

void resetArena(){
    chunk * thischunk = arena->fisrt;
    chunk * nextchunk = arena->fisrt->next;
    while(1){
        free(thischunk);
        if(nextchunk == NULL) {
            break;
        }
        thischunk = nextchunk;
        nextchunk = nextchunk->next;
    }
    chunkptr = arena->fisrt;
    arena->chunknum = 1;
    arena->fisrt = (chunk*)malloc(sizeof(chunk) + CHUNK_SIZE);
    memset(arena->fisrt, 0, sizeof(chunk) + CHUNK_SIZE);
    chunkptr = arena->fisrt;
    chunkptr->next = NULL;
    chunkptr->used = 0;

}

void freeArena(){
    chunk * thischunk = arena->fisrt;
    chunk * nextchunk = arena->fisrt->next;
    while(1){
        free(thischunk);
        if(nextchunk == NULL) {
            break;
        }
        thischunk = nextchunk;
        nextchunk = nextchunk->next;
    }
    free(arena);
    arena = NULL;
    chunkptr = NULL;
}

ASTNode * newASTNode(){
    ASTNode * newaddr = (ASTNode*)arenaMalloc(sizeof(ASTNode));
    memset(newaddr, 0, sizeof(ASTNode));
    return newaddr;
}

void startParser(){
    if(!new_parser()){
        printf("cant start parser!!!\n");
        return;
    }
    ASTNode * RootNode = parseProg();
    printASTtree(RootNode);
    closeParser();
}

void closeParser(){
    closeLexer();
    freeArena();
    arena = NULL;
}

void movePeeker(){
    peeker[currpeeker] = getToken();
    currpeeker = (currpeeker == 1) ? 0 : 1;
    nextpeeker = (nextpeeker == 1) ? 0 : 1;
}

bool skipToken(){
    if(peeker[currpeeker].type != TOKEN_SKIP){
        return false;
    }
    while(peeker[currpeeker].type == TOKEN_SKIP){
        movePeeker();
    }
    return true;
}

void synchronize(){
    size_t syncnt = 0;
    while(!isSyncPoint()){
        if(syncnt >= 66){
            closeParser();
            panic();
        }
        syncnt++;
        movePeeker();
    }
}

bool isSyncPoint(){
    if(peeker[currpeeker].type == TOKEN_FILE_END) return true;
    // structure boundry
    if(checkToken(TOKEN_SYMBOL, ";"))            return true;
    if(checkToken(TOKEN_KEYWORD, "end"))         return true;
    if(checkToken(TOKEN_KEYWORD, "begin"))       return true;
    // declare part begin
    if(checkToken(TOKEN_KEYWORD, "const"))       return true;
    if(checkToken(TOKEN_KEYWORD, "var"))         return true;
    if(checkToken(TOKEN_KEYWORD, "procedure"))   return true;
    // sentence begin
    if(checkToken(TOKEN_KEYWORD, "if"))          return true;
    if(checkToken(TOKEN_KEYWORD, "while"))       return true;
    if(checkToken(TOKEN_KEYWORD, "call"))        return true;
    if(checkToken(TOKEN_KEYWORD, "read"))        return true;
    if(checkToken(TOKEN_KEYWORD, "write"))       return true;
    if(checkToken(TOKEN_ID, NULL))               return true;
    // inner anchor point
    if(checkToken(TOKEN_KEYWORD, "then"))        return true;
    if(checkToken(TOKEN_KEYWORD, "do"))          return true;
    if(checkToken(TOKEN_KEYWORD, "else"))        return true;
    return false;
}

bool isStatementStart(){
    return checkToken(TOKEN_KEYWORD, "if")
        || checkToken(TOKEN_KEYWORD, "while")
        || checkToken(TOKEN_KEYWORD, "call")
        || checkToken(TOKEN_KEYWORD, "read")
        || checkToken(TOKEN_KEYWORD, "write")
        || checkToken(TOKEN_KEYWORD, "begin")
        || checkToken(TOKEN_ID, NULL);
}

bool checkCurrentToken(Token_Type type,const char * s){
    if(peeker[currpeeker].type != type){
        return false;
    }
    if(s != NULL && strcmp(s, peeker[currpeeker].data) != 0){
        return false;
    }

    return true;
}

bool checkNextToken(Token_Type type, const char * s){
    if(peeker[nextpeeker].type != type){
        return false;
    }
    if(s != NULL && strcmp(s, peeker[nextpeeker].data != 0)){
        return false;
    }

    return true;
}

bool expect(token tok){
    skipToken();
    if(!checkCurrentToken(tok.type, tok.data)){
        fprintf(fo, "expect \"%s\" at %zu %zu\n", tok.data, tok.row, tok.col);
        return false;
    }

    return true;
}

bool need(token tok){
    skipToken();
    if(!checkCurrentToken(tok.type, tok.data)){
        fprintf(fo, "need \"%s\" at %zu %zu\n", tok.data, tok.row, tok.col);
        movePeeker();
        skipToken();
        return false;
    }

    return true;
}

bool deserve(token tok){
    skipToken();
    if(!checkCurrentToken(tok.type, tok.data)){
        if(tok.type == TOKEN_ID)        fprintf(fo, "deserve ID at %zu %zu\n", tok.row, tok.col);
        if(tok.type == TOKEN_DIGITAL)   fprintf(fo, "deserve digital at %zu %zu\n", tok.row, tok.col);
        synchronize();
        return false;
    }

    return true;
}

ASTNode * parseProg(){
    

}