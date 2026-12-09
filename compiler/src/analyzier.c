#include "analyzier.h"

int currlevel = -1;

bool startAnalyzier(bool if_print){
    startParser(if_print);
    analyzeNode(RootNode->childs[1]);

    closeAnalyzier();
    return true;
}

void closeAnalyzier(){
    printf("analyze end\n");
    freeArena();
}


void analyzeNode(ASTNode * node){
    if(!node) return;
    switch (node->kind) {
        case ERROR:             return; break;
        case WARN:              return; break;
        case BLOCK:             analyzeBlock(node, 3); break;
        case FACTOR_ID:         analyzeFactorId(node);  break;
        case STATEMENT_CALL:    analyzeCall(node); break;
        case STATEMENT_ASSIGN:  analyzeAssign(node); break;
        default:{
            while(node->brother){
                analyzeNode(node->brother);
                node = node->brother;
            }
            for(int i = 0; i < 4; i++){
                if(node->childs[i]) analyzeNode(node->childs[i]);
            }
        }
    }
}

void analyzeBlock(ASTNode * block, int startOffset){
    currlevel++;

    int checkoutlist[256];
    int lenoflist = 0;

    // constant
    if(block->childs[0]){
        for(ASTNode * c = block->childs[0]->childs[0]; c; c = c->brother){
            if(findSymbol(c->childs[0]->tok.data)){
                printf("reuse const %s at %zu %zu\n",
                        c->childs[0]->tok.data, c->childs[0]->tok.row, c->childs[0]->tok.col);
                continue;
            }
            int value = atoi(c->childs[1]->tok.data);
            checkoutlist[lenoflist++] =
                addSymbol(c->childs[0]->tok.data, SYMBOL_CONST, currlevel, value, -1);
        }
    }

    // variable
    int varOffset = startOffset;
    if(block->childs[1]){
        for(ASTNode * v = block->childs[1]->childs[0]; v; v = v->brother){
            if(findSymbol(v->tok.data)){
                printf("reuse var %s at %zu %zu\n", v->tok.data, v->tok.row, v->tok.col);
                continue;
            }
            checkoutlist[lenoflist] =
                addSymbol(v->tok.data, SYMBOL_VAR, currlevel, varOffset++, -1);
        }
    }

    // procedure
    if(block->childs[2]){
        for(ASTNode * p = block->childs[2]; p; p = p->brother){
            if(findSymbol(p->childs[0]->tok.data)){
                printf("reuse proc %s at %zu %zu\n",
                        p->childs[0]->tok.data, p->childs[0]->tok.row, p->childs[0]->tok.col);
                continue;
            }

            int argc = 0;
            for(ASTNode * a = p->childs[1]; a; a = a->brother) argc++;

            // magic = -1, wait for fill the blank
            checkoutlist[lenoflist++] =
                addSymbol(p->childs[0]->tok.data, SYMBOL_PROC, currlevel, -1, argc);

            // enter new procedure, paramOffset start from 3
            currlevel++;
            int paramOffset = 3;
            for(ASTNode *a = p->childs[1]; a; a = a->brother){
                if(findSymbol(a->tok.data)){
                    printf("reuse param %s at %zu %zu\n", a->tok.data, a->tok.row, a->tok.col);
                    continue;
                }
                checkoutlist[lenoflist++] =
                    addSymbol(a->tok.data, SYMBOL_VAR, currlevel, paramOffset++, -1);
            }

            // recursively analyze block, inner variables startfrom paramOffset
            analyzeBlock(p->childs[2], paramOffset);

            currlevel--;
        }
    }

    // body
    analyzeNode(block->childs[3]);

    stepOutScope(checkoutlist, lenoflist);
    currlevel--;
}

void analyzeCall(ASTNode *call){
    Symbol *s = findSymbol(call->childs[0]->tok.data);
    if(!s){
        printf("undeclared call %s at %zu %zu\n",
                call->childs[0]->tok.data, call->childs[0]->tok.row, call->childs[0]->tok.col);
        return;
    }
    if(s->type != SYMBOL_PROC){
        printf("call %s is not a procedure\n", call->childs[0]->tok.data);
        return;
    }
    int argc = 0;
    for(ASTNode *a = call->childs[1]; a; a = a->brother){
        analyzeNode(a);
        argc++;
    }
    if(argc != s->argc){
        printf("argument count mismatch: %d vs %d at %zu %zu\n",
                argc, s->argc, call->childs[0]->tok.row, call->childs[0]->tok.col);
    }
    call->sym = s;
    call->childs[0]->sym = s;       
}

void analyzeFactorId(ASTNode *id){
    Symbol *s = findSymbol(id->tok.data);
    if(!s){
        printf("undeclared id %s at %zu %zu\n", id->tok.data, id->tok.row, id->tok.col);
        id->sym = NULL;
        return;
    }
    id->sym = s;
    if(id->brother) analyzeFactorId(id->brother);
}

void analyzeAssign(ASTNode *assign){
    analyzeNode(assign->childs[0]);
    if(assign->childs[0] && assign->childs[0]->sym){
        if(assign->childs[0]->sym->type == SYMBOL_CONST){
            printf("assign to const %s at %zu %zu\n",
                    assign->childs[0]->tok.data,
                    assign->childs[0]->tok.row, assign->childs[0]->tok.col);
        }
    }
    analyzeNode(assign->childs[1]);
}



