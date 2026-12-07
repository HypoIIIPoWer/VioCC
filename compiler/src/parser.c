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

void startParser(bool if_print_AST){
    if(!new_parser()){
        printf("cant start parser!!!\n");
        return;
    }
    ASTNode * RootNode = parseProg();
    if(if_print_AST){
    printASTtree(RootNode);
    }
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
    skipToken();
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
        statement->kind = STATEMENT_ASSIGN;
        statement->childs[0] = parseId();
        expect(TOKEN_SYMBOL, ":=");
        statement->childs[1] = parseExp();
    }else if(checkCurrentToken(TOKEN_KEYWORD, "if")){
        statement->kind = STATEMENT_IF;
        expect(TOKEN_KEYWORD, "if");
        statement->childs[0] = parseLexp();
        expect(TOKEN_KEYWORD, "then");
        statement->childs[1] = parseStatement();
        if(checkCurrentToken(TOKEN_KEYWORD, "else")){
            movePeeker();
            statement->childs[2] = parseStatement();
        }
    }else if(checkCurrentToken(TOKEN_KEYWORD, "while")){
        statement->kind = STATEMENT_WHILE;
        expect(TOKEN_KEYWORD, "while");
        statement->childs[0] = parseLexp();
        expect(TOKEN_KEYWORD, "do");
        statement->childs[1] = parseStatement();
    }else if(checkCurrentToken(TOKEN_KEYWORD, "call")){
        statement->kind = STATEMENT_CALL;
        expect(TOKEN_KEYWORD, "call");
        statement->childs[0] = parseId();
        expect(TOKEN_SYMBOL, "(");
        if(!checkCurrentToken(TOKEN_SYMBOL, ")")){
            statement->childs[1] = parseExp();
            ASTNode * callbrotracker = statement->childs[1];
            while(checkCurrentToken(TOKEN_SYMBOL, ",")){
                movePeeker();
                callbrotracker->brother = parseExp();
                callbrotracker = callbrotracker->brother;
            }
        }
        expect(TOKEN_SYMBOL, ")");
    }else if(checkCurrentToken(TOKEN_KEYWORD, "begin")){
        statement->kind = STATEMENT_BODY;
        statement->childs[0] = parseBody();
    }else if(checkCurrentToken(TOKEN_KEYWORD, "read")){
        statement->kind = STATEMENT_READ;
        expect(TOKEN_KEYWORD, "read");
        expect(TOKEN_SYMBOL, "(");
        statement->childs[0] = parseId();
        expect(TOKEN_SYMBOL, ")");
    }else if(checkCurrentToken(TOKEN_KEYWORD, "write")){
        statement->kind = STATEMENT_WRITE;
        expect(TOKEN_KEYWORD, "write");
        expect(TOKEN_SYMBOL, "(");
        statement->childs[0] = parseExp();
        ASTNode * writebrotracker = statement->childs[0];
        while(checkCurrentToken(TOKEN_SYMBOL, ",")){
            movePeeker();
            writebrotracker->brother = parseExp();
            writebrotracker = writebrotracker->brother;
        }
        expect(TOKEN_SYMBOL, ")");
    }else{
        statement->kind = ERROR;
        fprintf(fo, "cant parse statement at %zu %zu\n", 
        peeker[currpeeker].row, peeker[currpeeker].col);
        synchronize();
        return statement;
    }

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

//TODO: rewrite parseExp!!! bug here : haven't implement operate more than 3 times!!!
ASTNode * parseExp(){
    ASTNode * exp = newASTNode();

    if(    !checkCurrentToken(TOKEN_ID, NULL) 
        && !checkCurrentToken(TOKEN_SYMBOL, "+")
        && !checkCurrentToken(TOKEN_SYMBOL, "-")
        && !checkCurrentToken(TOKEN_INTEGER, NULL)
        && !checkCurrentToken(TOKEN_SYMBOL, "(")){
        exp->kind = ERROR;
        fprintf(fo, "cant parse exp at %zu %zu\n", 
        peeker[currpeeker].row, peeker[currpeeker].col);
        return exp;
    } // make sure that its a expression 

    ASTNode * aopbrotracker = NULL;
    ASTNode * termbrotracker = NULL;
    bool is_negative = false;
    if(checkCurrentToken(TOKEN_SYMBOL, "+") || checkCurrentToken(TOKEN_SYMBOL, "-")){
        exp->childs[2] = wrapCurrentTerminalNode(AOP);
    }
    exp->childs[0] = parseTerm();
    termbrotracker = exp->childs[0];
    while(checkCurrentToken(TOKEN_SYMBOL, "+") || checkCurrentToken(TOKEN_SYMBOL, "-")){
        if(aopbrotracker == NULL){
            exp->childs[1] = wrapCurrentTerminalNode(AOP);
            aopbrotracker = exp->childs[1];
        }else{
            aopbrotracker->brother = wrapCurrentTerminalNode(AOP);
            aopbrotracker = aopbrotracker->brother;
        }
        termbrotracker->brother = parseTerm();
        termbrotracker = termbrotracker->brother;
    }

    exp->kind = EXP;
    return exp;
}

ASTNode * parseTerm(){
    ASTNode * term = newASTNode();
    term->childs[0] = parseFactor();
    ASTNode * mopbrotracker = NULL;
    ASTNode * factorbrotracker = term->childs[0];
    while(checkCurrentToken(TOKEN_SYMBOL, "*") || checkCurrentToken(TOKEN_SYMBOL, "/")){
        if(mopbrotracker == NULL){
            term->childs[1] = wrapCurrentTerminalNode(MOP);
            mopbrotracker = term->childs[1];
        }else{
            mopbrotracker->brother = wrapCurrentTerminalNode(MOP);
            mopbrotracker = mopbrotracker->brother;
        }
        factorbrotracker->brother = parseFactor();
        factorbrotracker = factorbrotracker->brother;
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
    }else if(checkCurrentToken(TOKEN_SYMBOL, "(")){
        expect(TOKEN_SYMBOL, "(");
        factor->childs[0] = parseExp();
        expect(TOKEN_SYMBOL, ")");
    }else{
        factor->kind = ERROR;
        fprintf(fo, "cant parse factor at %zu %zu\n", 
        peeker[currpeeker].row, peeker[currpeeker].col);
        synchronize();
        return factor;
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

#ifdef PRINT_AST_

static const char *kindName(NodeKind kind){
    switch(kind){
        case ERROR:             return "ERROR";
        case WARN:              return "WARN";
        case NODE_DEFAULT:      return "NODE_DEFAULT";
        case PROG:              return "PROG";
        case BLOCK:             return "BLOCK";
        case CONDECL:           return "CONDECL";
        case CONST:             return "CONST";
        case VARDECL:           return "VARDECL";
        case PROC:              return "PROC";
        case BODY:              return "BODY";

        /* 旧枚举保留，避免 switch 漏项 */
        case STATEMENT:         return "STATEMENT";
        case IF:                return "IF";
        case WHILE:             return "WHILE";
        case CALL:              return "CALL";
        case READ:              return "READ";
        case WRITE:             return "WRITE";

        /* 你新细化的语句子类型 */
        case STATEMENT_ASSIGN:  return "ASSIGN";
        case STATEMENT_IF:      return "IF";
        case STATEMENT_WHILE:   return "WHILE";
        case STATEMENT_CALL:    return "CALL";
        case STATEMENT_BODY:    return "BODY_NESTED";
        case STATEMENT_READ:    return "READ";
        case STATEMENT_WRITE:   return "WRITE";

        case LEXP:              return "LEXP";
        case EXP:               return "EXP";
        case TERM:              return "TERM";
        case FACTOR:            return "FACTOR";
        case ODD:               return "ODD";
        case LOP:               return "LOP";
        case AOP:               return "AOP";
        case MOP:               return "MOP";
        case FACTOR_ID:         return "ID";
        case FACTOR_INTEGER:    return "INTEGER";
        default:                return "UNKNOWN";
    }
}

static void printNode(const ASTNode *node, int depth);

static void printIndent(int depth){
    for(int i = 0; i < depth; i++) fputs("  ", fast);
}

static void printBrothers(const ASTNode *node, int depth){
    for(const ASTNode *n = node; n != NULL; n = n->brother)
        printNode(n, depth);
}

static void printOperator(const ASTNode *op, int depth){
    if(!op) return;
    printIndent(depth);
    fprintf(fast, "%s %s\n", kindName(op->kind), op->tok.data);
}

/* ---------------- 表达式层 ---------------- */

/* FACTOR: childs[0] = id / integer / exp(括号) */
static void printFactor(const ASTNode *node, int depth){
    if(!node) return;
    if(node->kind != FACTOR){ printNode(node, depth); return; }
    printIndent(depth); fputs("FACTOR\n", fast);
    printBrothers(node->childs[0], depth + 1);
}

/* TERM: childs[0]=factor 链, childs[1]=mop 链
 * 交替打印: factor mop factor mop factor ... */
static void printTerm(const ASTNode *node, int depth){
    if(!node) return;
    if(node->kind != TERM){ printNode(node, depth); return; }
    printIndent(depth); fputs("TERM\n", fast);
    const ASTNode *f = node->childs[0];
    const ASTNode *m = node->childs[1];
    while(f){
        printFactor(f, depth + 1);
        f = f->brother;
        if(m){ printOperator(m, depth + 1); m = m->brother; }
    }
}

/* EXP: childs[2]=前置一元 +/- (可选), childs[0]=term 链, childs[1]=aop 链
 * 交替打印: [前置] term aop term aop term ... */
static void printExpr(const ASTNode *node, int depth){
    if(!node) return;
    if(node->kind != EXP){ printNode(node, depth); return; }
    printIndent(depth); fputs("EXP\n", fast);
    if(node->childs[2] && node->childs[2]->kind == AOP)
        printOperator(node->childs[2], depth + 1);
    const ASTNode *t = node->childs[0];
    const ASTNode *a = node->childs[1];
    while(t){
        printTerm(t, depth + 1);
        t = t->brother;
        if(a){ printOperator(a, depth + 1); a = a->brother; }
    }
}

/* LEXP: odd -> childs[0]=exp；二元 -> [exp, lop, exp] */
static void printLexp(const ASTNode *node, int depth){
    if(!node) return;
    if(node->kind != LEXP){ printNode(node, depth); return; }
    printIndent(depth); fputs("LEXP\n", fast);
    if(node->childs[1] && node->childs[1]->kind == LOP){
        printExpr(node->childs[0], depth + 1);
        printOperator(node->childs[1], depth + 1);
        printExpr(node->childs[2], depth + 1);
    }else{
        printIndent(depth + 1); fputs("ODD\n", fast);
        printExpr(node->childs[0], depth + 1);
    }
}

/* ---------------- 顶层节点 ---------------- */

static void printNode(const ASTNode *node, int depth){
    if(!node) return;
    if(node->kind == ERROR || node->kind == WARN) return;

    switch(node->kind){
        case PROG:
            printIndent(depth); fputs("PROG\n", fast);
            printBrothers(node->childs[0], depth + 1);   /* 程序名 */
            printNode(node->childs[1], depth + 1);       /* block */
            break;

        case BLOCK:
            printIndent(depth); fputs("BLOCK\n", fast);
            for(int i = 0; i < 4; i++)
                printBrothers(node->childs[i], depth + 1);
            break;

        case CONDECL:
            printIndent(depth); fputs("CONDECL\n", fast);
            printBrothers(node->childs[0], depth + 1);   /* CONST 链 */
            break;

        case CONST:
            printIndent(depth); fputs("CONST\n", fast);
            printNode(node->childs[0], depth + 1);       /* id */
            printNode(node->childs[1], depth + 1);       /* integer */
            break;

        case VARDECL:
        case NODE_DEFAULT:      /* parseVardecl 没设 kind，落在这 */
            printIndent(depth); fputs("VARDECL\n", fast);
            printBrothers(node->childs[0], depth + 1);   /* id 链 */
            break;

        case PROC:
            printIndent(depth); fputs("PROC\n", fast);
            printNode(node->childs[0], depth + 1);       /* 过程名 */
            if(node->childs[1]){
                printIndent(depth + 1); fputs("PARAMS\n", fast);
                printBrothers(node->childs[1], depth + 2);
            }
            printNode(node->childs[2], depth + 1);       /* block */
            break;

        case BODY:
            printIndent(depth); fputs("BODY\n", fast);
            printBrothers(node->childs[0], depth + 1);   /* statement 链 */
            break;

        /* ---- 语句子类型：直接按 kind 分派，不再靠结构猜 ---- */

        case STATEMENT_ASSIGN:
            printIndent(depth); fputs("ASSIGN\n", fast);
            printNode(node->childs[0], depth + 1);       /* ID */
            printNode(node->childs[1], depth + 1);       /* EXP */
            break;

        case STATEMENT_IF:
            printIndent(depth); fputs("IF\n", fast);
            printLexp(node->childs[0], depth + 1);
            printIndent(depth + 1); fputs("THEN\n", fast);
            if(node->childs[1]) printNode(node->childs[1], depth + 2);
            if(node->childs[2]){
                printIndent(depth + 1); fputs("ELSE\n", fast);
                printNode(node->childs[2], depth + 2);
            }
            break;

        case STATEMENT_WHILE:
            printIndent(depth); fputs("WHILE\n", fast);
            printLexp(node->childs[0], depth + 1);
            printIndent(depth + 1); fputs("DO\n", fast);
            if(node->childs[1]) printNode(node->childs[1], depth + 2);
            break;

        case STATEMENT_CALL:
            printIndent(depth); fputs("CALL\n", fast);
            printNode(node->childs[0], depth + 1);       /* 过程名 */
            if(node->childs[1])
                printBrothers(node->childs[1], depth + 1);  /* 实参 EXP 链 */
            break;

        case STATEMENT_BODY:
            /* 嵌套复合语句，直接打 childs[0] 的 BODY 节点 */
            printNode(node->childs[0], depth);
            break;

        case STATEMENT_READ:
            printIndent(depth); fputs("READ\n", fast);
            printBrothers(node->childs[0], depth + 1);   /* ID 链 */
            break;

        case STATEMENT_WRITE:
            printIndent(depth); fputs("WRITE\n", fast);
            printBrothers(node->childs[0], depth + 1);   /* EXP 链 */
            break;

        /* ---- 表达式层节点（作为上层调用入口） ---- */

        case LEXP:   printLexp(node, depth);   break;
        case EXP:    printExpr(node, depth);   break;
        case TERM:   printTerm(node, depth);   break;
        case FACTOR: printFactor(node, depth); break;

        case FACTOR_ID:
            printIndent(depth);
            fprintf(fast, "ID %s\n", node->tok.data);
            break;

        case FACTOR_INTEGER:
            printIndent(depth);
            fprintf(fast, "INTEGER %s\n", node->tok.data);
            break;

        case LOP: case AOP: case MOP:
            printOperator(node, depth);
            break;

        /* 旧的 STATEMENT/IF/WHILE/... 不再产生，但保留兜底 */
        case STATEMENT:
        case IF:
        case WHILE:
        case CALL:
        case READ:
        case WRITE:
        default:
            printIndent(depth);
            fprintf(fast, "%s\n", kindName(node->kind));
            for(int i = 0; i < 4; i++)
                printBrothers(node->childs[i], depth + 1);
            break;
    }
}

void printASTtree(const ASTNode *node){
    printBrothers(node, 0);
}

#endif /* PRINT_AST_ */
