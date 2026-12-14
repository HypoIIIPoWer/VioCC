#include "genarator.h"

int codeLen = 0;
size_t currentLevel = 0;

static void emit(int F, int L, int A){
    if(codeLen >= CODE_SIZE){
        fprintf(stderr, "CODE overflow at %d\n", codeLen);
        return;
    }
    code[codeLen++] = new_instruction(F, L, A);
}

int countLocals(ASTNode *block){
    int n = 0;
    if(block && block->childs[1]){
        for(ASTNode *v = block->childs[1]->childs[0]; v; v = v->brother) n++;
    }
    return n;
}

int opcodeOf(const char *op){
    if(!op) return -1;
    if(strcmp(op, "+")  == 0) return OPRATE_PLUS;
    if(strcmp(op, "-")  == 0) return OPRATE_MINUS;
    if(strcmp(op, "*")  == 0) return OPRATE_MUTIPLY;
    if(strcmp(op, "/")  == 0) return OPRATE_DIVIDE;
    if(strcmp(op, "=")  == 0) return OPRATE_EQUAL;
    if(strcmp(op, "<>") == 0) return OPRATE_UNEQUAL;
    if(strcmp(op, "<")  == 0) return OPRATE_LESS;
    if(strcmp(op, "<=") == 0) return OPRATE_LESS_EQUAL;
    if(strcmp(op, ">")  == 0) return OPRATE_GREATER;
    if(strcmp(op, ">=") == 0) return OPRATE_GREATER_EQUAL;
    return -1;
}

bool startGenarator(bool if_print){
    startAnalyzier(if_print);    
   
    if(!RootNode || RootNode->kind != PROG) return false;

    ASTNode *mainBlock = RootNode->childs[1];
    if(!mainBlock) return false;

    emit(INS_INT, 0, countLocals(mainBlock));

    int skipProcIdx = codeLen;
    emit(INS_JMP, 0, 0);

    for(ASTNode *proc = mainBlock->childs[2]; proc; proc = proc->brother)
        genProc(proc);

    code[skipProcIdx].A = codeLen;
    genBody(mainBlock->childs[3]);
    emit(INS_OPR, 0, OPRATE_RETURN);

    closeGenarator();
    return true;
}

void closeGenarator(){
    printf("genarator end\n");
}

void genFactor(ASTNode *factor){
    if(!factor || factor->kind != FACTOR) return;
    ASTNode *inner = factor->childs[0];
    if(!inner) return;

    if(inner->kind == FACTOR_ID){
        Symbol *s = inner->sym;
        if(!s) return;                         
        if(s->type == SYMBOL_CONST){
            emit(INS_LIT, 0, s->magic);         
        }else if(s->type == SYMBOL_VAR){
            emit(INS_LOD, currentLevel - s->level, s->magic);
        }
    }else if(inner->kind == FACTOR_INTEGER){
        emit(INS_LIT, 0, atoi(inner->tok.data));
    }else if(inner->kind == EXP){
        genExpr(inner);                       
    }
}

void genTerm(ASTNode *term){
    if(!term || term->kind != TERM) return;
    ASTNode *f = term->childs[0];
    ASTNode *m = term->childs[1];
    if(!f) return;
    genFactor(f);
    f = f->brother;
    while(f && m){
        genFactor(f);
        emit(INS_OPR, 0, opcodeOf(m->tok.data));
        f = f->brother;
        m = m->brother;
    }
}

void genExpr(ASTNode *exp){
    if(!exp || exp->kind != EXP) return;
    ASTNode *t = exp->childs[0];
    ASTNode *a = exp->childs[1];
    if(!t) return;

    genTerm(t);
    if(exp->childs[2] && exp->childs[2]->kind == AOP
       && strcmp(exp->childs[2]->tok.data, "-") == 0){
        emit(INS_OPR, 0, OPRATE_NEGATIVE);
    }

    t = t->brother;
    while(t && a){
        genTerm(t);
        emit(INS_OPR, 0, opcodeOf(a->tok.data));
        t = t->brother;
        a = a->brother;
    }
}

void genLexp(ASTNode *lexp){
    if(!lexp || lexp->kind != LEXP) return;
    if(lexp->childs[1] && lexp->childs[1]->kind == LOP){
        genExpr(lexp->childs[0]);
        genExpr(lexp->childs[2]);
        emit(INS_OPR, 0, opcodeOf(lexp->childs[1]->tok.data));
    }
}

void genStatement(ASTNode *stmt){
    if(!stmt) return;
    switch(stmt->kind){
        case STATEMENT_ASSIGN: {
            genExpr(stmt->childs[1]);
            Symbol *s = stmt->childs[0] ? stmt->childs[0]->sym : NULL;
            if(s) emit(INS_STO, currentLevel - s->level, s->magic);
            break;
        }
        case STATEMENT_IF: {
            genLexp(stmt->childs[0]);
            int jpcIdx = codeLen;
            emit(INS_JPC, 0, 0);                
            genStatement(stmt->childs[1]);
            if(stmt->childs[2]){
                int jmpIdx = codeLen;
                emit(INS_JMP, 0, 0);            
                code[jpcIdx].A = codeLen;       
                genStatement(stmt->childs[2]);
                code[jmpIdx].A = codeLen;       
            }else{
                code[jpcIdx].A = codeLen;       
            }
            break;
        }
        case STATEMENT_WHILE: {
            int loopStart = codeLen;
            genLexp(stmt->childs[0]);
            int jpcIdx = codeLen;
            emit(INS_JPC, 0, 0);
            genStatement(stmt->childs[1]);
            emit(INS_JMP, 0, loopStart);
            code[jpcIdx].A = codeLen;
            break;
        }
        case STATEMENT_CALL: {
            emit(INS_INT, 0, 3);
            int argc = 0;
            for(ASTNode *a = stmt->childs[1]; a; a = a->brother) argc++;
            for(ASTNode *a = stmt->childs[1]; a; a = a->brother) genExpr(a);
            emit(INS_LIT, 0, argc);               // push argc in stack top
            Symbol *p = stmt->sym;
            if(!p && stmt->childs[0]) p = stmt->childs[0]->sym;
            if(p) emit(INS_CAL, currentLevel - p->level, p->magic);   
            break;
        }
        case STATEMENT_BODY:
            genBody(stmt->childs[0]);
            break;

        case STATEMENT_READ: {
            for(ASTNode *id = stmt->childs[0]; id; id = id->brother){
                Symbol *s = id->sym;
                if(s) emit(INS_RED, currentLevel - s->level, s->magic);
            }
            break;
        }
        case STATEMENT_WRITE: {
            for(ASTNode *e = stmt->childs[0]; e; e = e->brother){
                genExpr(e);
                emit(INS_WRT, 0, 0);
            }
            break;
        }
        default: break;
    }
}

void genBody(ASTNode *body){
    if(!body || body->kind != BODY) return;
    for(ASTNode *s = body->childs[0]; s; s = s->brother)
        genStatement(s);
}

void genProc(ASTNode *proc){
    if(!proc || proc->kind != PROC) return;
    Symbol *p = proc->childs[0] ? proc->childs[0]->sym : NULL;
    if(p) p->magic = codeLen;

    int argc = p ? p->argc : 0;
    ASTNode *block = proc->childs[2];
    int localCount = countLocals(block);

    currentLevel++;
    emit(INS_INT, 0, localCount);

    int skipNestedIdx = codeLen;
    emit(INS_JMP, 0, 0);

    for(ASTNode *nested = block->childs[2]; nested; nested = nested->brother)
        genProc(nested);

    code[skipNestedIdx].A = codeLen;
    genBody(block->childs[3]);
    emit(INS_OPR, 0, OPRATE_RETURN);
    currentLevel--;
}
