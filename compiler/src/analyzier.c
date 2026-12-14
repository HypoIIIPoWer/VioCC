#include "analyzier.h"

int currlevel = 0;

bool startAnalyzier(bool if_print){
    startParser(if_print);
    if(RootNode)    analyzeProg(RootNode);

    closeAnalyzier();
    return true;
}

void closeAnalyzier(){
    printf("analyze end\n");
}

static int localcount(ASTNode * node){
    int len = 0;
    for(node; node; node = node->brother){
        len++;
    }
    return len;
}

static Symbol * lookup(ASTNode * node){
    token tok = node->tok;
    Symbol * s = findSymbol(tok.data);
    if(s) return s;
    printf("undefined id %s at %zu %zu\n", tok.data, tok.row, tok.col);
    return NULL;
}

SymbolwithHash addSymbol(const char * name, SymbolType type, int level, int magic, int argc){
    Symbol * sym = new_symbol();
    strcpy(sym->name, name);
    sym->type = type;
    sym->level = level;
    sym->magic = magic;
    sym->argc = argc;
    int houseinheaven = (int)hash(name);
    sym->next = HeavenOfSymbol[houseinheaven];
    HeavenOfSymbol[houseinheaven] = sym;
    SymbolwithHash swh;
    swh.sym = sym;
    swh.hash = houseinheaven;
    swh.is_reused = false;
    return swh;
}

SymbolwithHash addConstSym(ASTNode * constid, int level, ASTNode * value){
    token tok = constid->tok;
    if(findSymbol(tok.data)){
        SymbolwithHash swh;
        printf("reuse const id %s at %zu %zu\n", tok.data, tok.row, tok.col);
        swh.is_reused = true;
        return swh;
    }
    return addSymbol(tok.data, SYMBOL_CONST, currlevel, atoi(value->tok.data), -1);
}

SymbolwithHash addVarSym(ASTNode * varid, int level, int offset){
    token tok = varid->tok;
    if(findSymbol(tok.data)){
        SymbolwithHash swh;
        printf("reuse var id %s at %zu %zu\n", tok.data, tok.row, tok.col);
        swh.is_reused = true;
        return swh;
    }
    return addSymbol(tok.data, SYMBOL_VAR, currlevel, offset, -1);
}

SymbolwithHash addProcSym(ASTNode * procid, int level, int codeindex, int argc){
    token tok = procid->tok;
    if(findSymbol(tok.data)){
        SymbolwithHash swh;
        printf("reuse proc id %s at %zu %zu\n", tok.data, tok.row, tok.col);
        swh.is_reused = true;
        return swh;
    }
    return addSymbol(tok.data, SYMBOL_PROC, currlevel, codeindex, argc);
}

//id在语法分析阶段分析过了，直接分析第一个主block，level从0开始
void analyzeProg(ASTNode * prog){
    if(prog->childs[0]) addProcSym(prog->childs[0], -1, -1, -1); //主过程永远占用一个id名
    if(prog->childs[1]) analyzeBlock(prog->childs[1], NULL);
}

void analyzeBlock(ASTNode * block, ASTNode * argv){
    if(!block) return;

    int checkoutlist[256];
    int lenoflist = 0;
    int lenofvars = 0;

    //先处理参数链表，将参数视为普通变量并计算偏移
    for(argv; argv; argv = argv->brother){
        SymbolwithHash swh = addVarSym(argv, currlevel, lenofvars);
        if(!swh.is_reused){
            checkoutlist[lenoflist] = swh.hash;
            lenoflist++;
            lenofvars++;
        }
    }

    //常量
    if(block->childs[0] && block->childs[0]->childs[0]){
        for(ASTNode * constants = block->childs[0]->childs[0]; 
            constants && constants->childs[0] && constants->childs[1]; 
            constants = constants->brother){
            SymbolwithHash swh = addConstSym(constants->childs[0], currlevel, constants->childs[1]);
            if(!swh.is_reused) {
                checkoutlist[lenoflist] = swh.hash;
                lenoflist++;
            }
        }
    }

    //变量
    if(block->childs[1] && block->childs[1]->childs[0]){
        for(ASTNode * variables = block->childs[1]->childs[0];
            variables;
            variables = variables->brother){
            SymbolwithHash swh = addVarSym(variables, currlevel, lenofvars);
            if(!swh.is_reused){
                checkoutlist[lenoflist] = swh.hash;
                lenoflist++;
                lenofvars++;
            }
        }        
    }

    //过程
    if(block->childs[2]){
        for(ASTNode * procedures = block->childs[2];
            procedures;
            procedures = procedures->brother){
            SymbolwithHash swh = addProcSym(procedures->childs[0], 
                    currlevel, -1, // 代码索引待回填
                    localcount(procedures->childs[1])); //直接数出参数数量，仅用于填入
            if(swh.is_reused) continue;// 如果重复声明则报错且跳过
            procedures->childs[0]->sym = swh.sym;
            checkoutlist[lenoflist] = swh.hash;
            lenoflist++;
            currlevel++;
            analyzeBlock(procedures->childs[2], procedures->childs[1]);
            currlevel--;
        }    
    }

    //body
    if(block->childs[3]){
        analyzeBody(block->childs[3]);
    }

    stepOutScope(checkoutlist, lenoflist);
}

void analyzeBody(ASTNode * body){
    for(ASTNode * stmt = body->childs[0]; stmt; stmt= stmt->brother){
        analyzeStatement(stmt); 
    }
}

void analyzeStatement(ASTNode * stmt){
    if(!stmt) return;
    switch (stmt->kind) {
        case STATEMENT_ASSIGN:
            analyzeAssign(stmt);
            break;
        case STATEMENT_IF:
            analyzeIf(stmt);
            break;
        case STATEMENT_WHILE:
            analyzeWhile(stmt);
            break;
        case STATEMENT_BODY:
            analyzeBody(stmt->childs[0]);
            break;
        case STATEMENT_CALL:
            analyzeCall(stmt);
            break;
        case STATEMENT_READ:
            analyzeRead(stmt);
            break;
        case STATEMENT_WRITE:
            analyzeWrite(stmt);
            break;
        default:
            break;
    } 
}

void analyzeAssign(ASTNode * assgin){
    ASTNode * id = assgin->childs[0];
    if(id){
        Symbol * sym = lookup(id);
        if(sym && sym->type == SYMBOL_CONST){
            printf("trying to assgin to a const %s at %zu %zu", 
                    id->tok.data, id->tok.row, id->tok.col);
        }else{
            id->sym = sym;
        }
    }
    if(assgin->childs[1]) analyzeExp(assgin->childs[1]);
}

void analyzeIf(ASTNode * ifstmt){
    analyzeLexp(ifstmt->childs[0]);
    analyzeStatement(ifstmt->childs[1]);
    analyzeStatement(ifstmt->childs[2]);
}

void analyzeWhile(ASTNode * whistmt){
    analyzeLexp(whistmt->childs[0]);
    analyzeStatement(whistmt->childs[1]);
}

void analyzeCall(ASTNode * call){
    if(!call) return;
    ASTNode * id = call->childs[0];
    Symbol * sym = lookup(id);
    if(sym) id->sym = sym;
    for(ASTNode * exp = call->childs[1]; exp; exp = exp->brother){
        analyzeExp(exp);
    }
}

void analyzeRead(ASTNode * read){
    if(!read) return;
    for(ASTNode * id = read->childs[0]; id; id = id->brother){
        Symbol * sym = lookup(id);
        if(!sym) continue;
        if(sym->type == SYMBOL_CONST){
            printf("trying to assgin to a const %s at %zu %zu", 
                    id->tok.data, id->tok.row, id->tok.col);

        }else{
            id->sym = sym;
        }        
    }
}

void analyzeWrite(ASTNode * write){
    if(!write) return;
    for(ASTNode * exp = write->childs[0]; exp; exp = exp->brother){
        analyzeExp(exp);
    }
}

void analyzeLexp(ASTNode * lexp){
    if(!lexp) return;
    if(lexp->childs[0]) analyzeExp(lexp->childs[0]);
    if(lexp->childs[2]) analyzeExp(lexp->childs[2]);
}

void analyzeExp(ASTNode * exp){
    if(!exp) return;
    for(ASTNode * term = exp->childs[0]; term; term = term->brother){
        analyzeTerm(term);
    }
}

void analyzeTerm(ASTNode * term){
    if(!term) return;
    for(ASTNode * factor = term->childs[0]; factor; factor = factor->brother){
        analyzeFactor(factor);
    }
}

void analyzeFactor(ASTNode * factor){
    if(!factor) return;
    ASTNode * inner = factor->childs[0];
    if(!inner) return;
    if(inner->kind == FACTOR_ID){
        Symbol * sym = lookup(inner);
        if(sym) inner->sym = sym;
    }
    else if(inner->kind == EXP){
        analyzeExp(inner);
    }
}










