#include"parser.h"


token peeker[2] = {0};
size_t currpeeker = 0;
size_t nextpeeker = 1;
Arena * arena = NULL;
chunk * chunkptr = NULL;
FILE * fast = NULL;
size_t depth = 0;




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

    fast = fopen("ASTtree.txt", "w");
    if(fast == NULL){
        printf("cant read or write file!!!\n");
        return false;
    }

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
    newaddr->brother = NULL;
    newaddr->childs[0] = NULL;
    newaddr->childs[1] = NULL;
    newaddr->childs[2] = NULL;
    newaddr->childs[3] = NULL;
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
    fclose(fast);
    fast = NULL;
    closeLexer();
    freeArena();
    arena = NULL;
}

void movePeeker(){
    peeker[currpeeker] = getToken();
    currpeeker = (currpeeker == 1) ? 0 : 1;
    nextpeeker = (nextpeeker == 1) ? 0 : 1;
    skipToken();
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
    if(checkCurrentToken(TOKEN_SYMBOL, ";"))            return true;
    if(checkCurrentToken(TOKEN_KEYWORD, "end"))         return true;
    if(checkCurrentToken(TOKEN_KEYWORD, "begin"))       return true;
    // declare part begin
    if(checkCurrentToken(TOKEN_KEYWORD, "const"))       return true;
    if(checkCurrentToken(TOKEN_KEYWORD, "var"))         return true;
    if(checkCurrentToken(TOKEN_KEYWORD, "procedure"))   return true;
    // sentence begin
    if(checkCurrentToken(TOKEN_KEYWORD, "if"))          return true;
    if(checkCurrentToken(TOKEN_KEYWORD, "while"))       return true;
    if(checkCurrentToken(TOKEN_KEYWORD, "call"))        return true;
    if(checkCurrentToken(TOKEN_KEYWORD, "read"))        return true;
    if(checkCurrentToken(TOKEN_KEYWORD, "write"))       return true;
    if(checkCurrentToken(TOKEN_ID, NULL))               return true;
    // inner anchor point
    if(checkCurrentToken(TOKEN_KEYWORD, "then"))        return true;
    if(checkCurrentToken(TOKEN_KEYWORD, "do"))          return true;
    if(checkCurrentToken(TOKEN_KEYWORD, "else"))        return true;
    return false;
}

bool isStatementStart(){
    return checkCurrentToken(TOKEN_KEYWORD, "if")
        || checkCurrentToken(TOKEN_KEYWORD, "while")
        || checkCurrentToken(TOKEN_KEYWORD, "call")
        || checkCurrentToken(TOKEN_KEYWORD, "read")
        || checkCurrentToken(TOKEN_KEYWORD, "write")
        || checkCurrentToken(TOKEN_KEYWORD, "begin")
        || checkCurrentToken(TOKEN_ID, NULL);
}

bool isTerminal(const ASTNode * node){
    if(node->kind == LOP || node->kind == AOP || node->kind == MOP
    || node->kind == FACTOR_ID || node->kind == FACTOR_INTEGER) return true;

    return false;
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
    if(s != NULL && strcmp(s, peeker[nextpeeker].data) != 0){
        return false;
    }

    return true;
}

ASTNode * wrapCurrentTerminalNode(NodeKind kind){
    ASTNode * newnode = newASTNode();
    skipToken();
    newnode->kind = kind;
    newnode->tok = peeker[currpeeker];
    movePeeker();
    return newnode;
}

static const char * tokenTypeName(Token_Type type){
    switch(type){
        case TOKEN_ERROR:       return "ERROR";
        case TOKEN_FILE_END:    return "FILE_END";
        case TOKEN_SKIP:        return "SKIP";
        case TOKEN_KEYWORD:     return "KEYWORD";
        case TOKEN_SYMBOL:      return "SYMBOL";
        case TOKEN_ID:          return "ID";
        case TOKEN_INTEGER:     return "DIGITAL";
        case NEED_PAGE:         return "NEED_PAGE";
        default:                return "WTF???";
    }
}

bool expect(Token_Type type, const char * s){
    skipToken();
    if(!checkCurrentToken(type, s)){
        fprintf(fo, "expect \"%s\"(%s) at %zu %zu, got \"%s\"(%s) at %zu %zu\n",
                s ? s : "any", tokenTypeName(type),
                peeker[currpeeker].row, peeker[currpeeker].col,
                peeker[currpeeker].data, tokenTypeName(peeker[currpeeker].type),
                peeker[currpeeker].row, peeker[currpeeker].col);
        return false;
    }

    movePeeker();
    return true;
}

bool need(Token_Type type, const char * s){
    skipToken();
    if(!checkCurrentToken(type, s)){
        fprintf(fo, "need \"%s\"(%s) at %zu %zu, got \"%s\"(%s) at %zu %zu\n",
                s ? s : "any", tokenTypeName(type),
                peeker[currpeeker].row, peeker[currpeeker].col,
                peeker[currpeeker].data, tokenTypeName(peeker[currpeeker].type),
                peeker[currpeeker].row, peeker[currpeeker].col);
        movePeeker();
        return false;
    }

    movePeeker();
    return true;
}

bool deserve(Token_Type type, const char * s){
    skipToken();
    if(!checkCurrentToken(type, s)){
        fprintf(fo, "deserve \"%s\"(%s) at %zu %zu, got \"%s\"(%s) at %zu %zu\n",
                s ? s : "any", tokenTypeName(type),
                peeker[currpeeker].row, peeker[currpeeker].col,
                peeker[currpeeker].data, tokenTypeName(peeker[currpeeker].type),
                peeker[currpeeker].row, peeker[currpeeker].col);
        synchronize();
        return false;
    }


    return true;
}

ASTNode * parseProg(){
    ASTNode * prog = newASTNode();
    expect(TOKEN_KEYWORD, "program");
    prog->childs[0] = parseId();
    expect(TOKEN_SYMBOL, ";");
    prog->childs[1] = parseBlock();

    prog->kind = PROG;
    return prog;
}

ASTNode * parseBlock(){
    ASTNode * block = newASTNode();
    if(checkCurrentToken(TOKEN_KEYWORD, "const")){
        block->childs[0] = parseCondcel();
    }
    if(checkCurrentToken(TOKEN_KEYWORD, "var")){
        block->childs[1] = parseVardecl();
    }
    if(checkCurrentToken(TOKEN_KEYWORD, "procedure")){
        block->childs[2] = parseProc();
    }
    block->childs[3] = parseBody();

    block->kind = BLOCK;
    return block;
}

ASTNode * parseCondcel(){
    ASTNode * condcel = newASTNode();
    expect(TOKEN_KEYWORD, "const");
    condcel->childs[0] = parseConst();
    expect(TOKEN_SYMBOL, ";");

    condcel->kind = CONDECL;
    return condcel;
}

ASTNode * parseConst(){
    ASTNode * myconst = newASTNode();
    myconst->childs[0] = parseId();
    expect(TOKEN_SYMBOL, ":=");
    myconst->childs[1] = parseInteger();
    if(checkCurrentToken(TOKEN_SYMBOL, ",")){
        movePeeker();
        myconst->brother = parseConst();
    }

    myconst->kind = CONST;
    return myconst;
}

ASTNode * parseVardecl(){
    ASTNode * vardecl = newASTNode();
    expect(TOKEN_KEYWORD, "var");
    vardecl->childs[0] = parseId();
    expect(TOKEN_SYMBOL, ";");

    return vardecl;
}

ASTNode * parseProc(){
    ASTNode * proc = newASTNode();
    expect(TOKEN_KEYWORD, "procedure");
    proc->childs[0] = parseId();
    expect(TOKEN_SYMBOL, "(");
    if(checkCurrentToken(TOKEN_ID, NULL)){
    proc->childs[1] = parseId();
    }
    expect(TOKEN_SYMBOL, ")");
    expect(TOKEN_SYMBOL, ";");
    proc->childs[2] = parseBlock();
    if(checkCurrentToken(TOKEN_SYMBOL, ";")){
        movePeeker();
        proc->brother = parseProc();
    }

    proc->kind = PROC;
    return proc;
}

ASTNode * parseBody(){
    ASTNode * body = newASTNode();
    expect(TOKEN_KEYWORD, "begin");
    body->childs[0] = parseStatement();
    ASTNode * brotrack = body->childs[0];
    while(checkCurrentToken(TOKEN_SYMBOL, ";")){
        movePeeker();
        brotrack->brother = parseStatement();
        brotrack = brotrack->brother;
    }
    expect(TOKEN_KEYWORD, "end");

    body->kind = BODY;
    return body;
}

ASTNode * parseStatement(){
    ASTNode * statement = newASTNode();
    if(checkCurrentToken(TOKEN_ID, NULL)){
        statement->childs[0] = parseId();
        expect(TOKEN_SYMBOL, ":=");
        statement->childs[1] = parseExp();
    }else if(checkCurrentToken(TOKEN_KEYWORD, "if")){
        expect(TOKEN_KEYWORD, "if");
        statement->childs[0] = parseLexp();
        expect(TOKEN_KEYWORD, "then");
        statement->childs[1] = parseStatement();
        if(expect(TOKEN_KEYWORD, "else")){
            statement->childs[2] = parseStatement();
        }
    }else if(checkCurrentToken(TOKEN_KEYWORD, "while")){
        expect(TOKEN_KEYWORD, "while");
        statement->childs[0] = parseLexp();
        expect(TOKEN_KEYWORD, "do");
        statement->childs[1] = parseStatement();
    }else if(checkCurrentToken(TOKEN_KEYWORD, "call")){
        expect(TOKEN_KEYWORD, "call");
        statement->childs[0] = parseId();
        expect(TOKEN_SYMBOL, "(");
        statement->childs[1] = parseExp();
        expect(TOKEN_SYMBOL, ")");
    }else if(checkCurrentToken(TOKEN_KEYWORD, "begin")){
        statement->childs[0] = parseBody();
    }else if(checkCurrentToken(TOKEN_KEYWORD, "read")){
        expect(TOKEN_KEYWORD, "read");
        expect(TOKEN_SYMBOL, "(");
        statement->childs[0] = parseId();
        expect(TOKEN_SYMBOL, ")");
    }else if(checkCurrentToken(TOKEN_KEYWORD, "write")){
        expect(TOKEN_KEYWORD, "write");
        expect(TOKEN_SYMBOL, "(");
        statement->childs[0] = parseExp();
        expect(TOKEN_SYMBOL, ")");
    }else{
        statement->kind = ERROR;
        fprintf(fo, "cant parse statement at %zu %zu\n", 
        peeker[currpeeker].row, peeker[currpeeker].col);
        synchronize();
        return statement;
    }

    statement->kind = STATEMENT;
    return statement;
}

ASTNode * parseLexp(){
    ASTNode * lexp = newASTNode();
    if(checkCurrentToken(TOKEN_KEYWORD, "odd")){
        expect(TOKEN_KEYWORD, "odd");
        lexp->childs[0] = parseExp();
    }else if(checkCurrentToken(TOKEN_ID, NULL) 
        || checkCurrentToken(TOKEN_SYMBOL, "+")
        || checkCurrentToken(TOKEN_SYMBOL, "-")
        || checkCurrentToken(TOKEN_INTEGER, NULL)){
        lexp->childs[0] = parseExp();
        lexp->childs[1] = wrapCurrentTerminalNode(LOP); // trust OK?
        lexp->childs[2] = parseExp();    
    }else{
        lexp->kind = ERROR;
        fprintf(fo, "cant parse lexp at %zu %zu\n", 
        peeker[currpeeker].row, peeker[currpeeker].col);
        synchronize();
        return lexp;
    }

    lexp->kind = LEXP;
    return lexp;
}

ASTNode * parseExp(){
    ASTNode * exp = newASTNode();

    if(    !checkCurrentToken(TOKEN_ID, NULL) 
        && !checkCurrentToken(TOKEN_SYMBOL, "+")
        && !checkCurrentToken(TOKEN_SYMBOL, "-")
        && !checkCurrentToken(TOKEN_INTEGER, NULL)){
        exp->kind = ERROR;
        fprintf(fo, "cant parse exp at %zu %zu\n", 
        peeker[currpeeker].row, peeker[currpeeker].col);
        return exp;
    } // make sure that its a expression 

    if(checkCurrentToken(TOKEN_SYMBOL, "+") || checkCurrentToken(TOKEN_SYMBOL, "-")){
        exp->childs[0] = wrapCurrentTerminalNode(AOP);
    }
    exp->childs[1] = parseTerm();
    if(checkCurrentToken(TOKEN_SYMBOL, "+") || checkCurrentToken(TOKEN_SYMBOL, "-")){
        exp->childs[2] = wrapCurrentTerminalNode(AOP);
        exp->childs[3] = parseTerm();
    }
    if(checkCurrentToken(TOKEN_SYMBOL, ",")){
        movePeeker();
        exp->brother = parseExp();
    }

    exp->kind = EXP;
    return exp;
}

ASTNode * parseTerm(){
    ASTNode * term = newASTNode();
    term->childs[0] = parseFactor();
    if(checkCurrentToken(TOKEN_SYMBOL, "*") || checkCurrentToken(TOKEN_SYMBOL, "/")){
        term->childs[1] = wrapCurrentTerminalNode(MOP);
        term->childs[2] = parseFactor();
    }

    term->kind = TERM;
    return term;
}

ASTNode * parseFactor(){
    ASTNode * factor = newASTNode();
    if(checkCurrentToken(TOKEN_ID, NULL)){
        factor->childs[0] = parseId();
    }else if(checkCurrentToken(TOKEN_INTEGER, NULL)){
        factor->childs[0] = parseInteger();
    }else{
        factor->childs[0] = parseExp();
    }

    factor->kind = FACTOR;
    return factor;
}

ASTNode * parseId(){
    ASTNode * id =newASTNode();
    if(deserve(TOKEN_ID, NULL)){
        id->kind = FACTOR_ID;
        id->tok = peeker[currpeeker];
        movePeeker();
    }else{
        id->kind = WARN;
    }

    if(checkCurrentToken(TOKEN_SYMBOL, ",")){
        movePeeker();
        id->brother = parseId();
    }

    return id;
}

ASTNode * parseInteger(){
    ASTNode * integer = newASTNode();
    if(deserve(TOKEN_INTEGER, NULL)){
        integer->kind = FACTOR_INTEGER;
        integer->tok = peeker[currpeeker];
        movePeeker();
    }else{
        integer->kind = WARN;
    }

    return integer;
}

void printASTtree(const ASTNode * node){
    if(node->kind == ERROR || node->kind == WARN) return;
    if(isTerminal(node)){
        fprintf(fast, node->tok.data);
        return;
    }

}