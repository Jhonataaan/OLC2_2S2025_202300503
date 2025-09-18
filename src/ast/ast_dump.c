#include "ast_dump.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

typedef struct { char* buf; size_t len; size_t cap; } SB;

static void sb_init(SB* sb){ sb->cap=1024; sb->len=0; sb->buf=(char*)malloc(sb->cap); if(sb->buf) sb->buf[0]='\0'; }
static void sb_free(SB* sb){ if(sb->buf) free(sb->buf); }
static void sb_append(SB* sb, const char* fmt, ...){
    if(!sb->buf) return;
    while(1){
        va_list ap;
        va_start(ap, fmt);
        size_t avail = sb->cap - sb->len;
        int n = vsnprintf(sb->buf + sb->len, avail, fmt, ap);
        va_end(ap);
        if(n < 0) return;
        if((size_t)n < avail){
            sb->len += (size_t)n;
            return;
        }
        size_t newCap = sb->cap * 2 + (size_t)n + 32;
        char* nb = (char*)realloc(sb->buf, newCap);
        if(!nb) return;
        sb->buf = nb;
        sb->cap = newCap;
        continue;
    }
}

static void dumpTextRec(AbstractExpresion* n, int depth, SB* sb){
    if(!n){ sb_append(sb, "%*s<null>\n", depth*2, ""); return; }
    AbstractExpresion* cur = n;
    while(cur && cur->tag && strcmp(cur->tag, "Bloque")==0 && cur->numHijos==1){
        AbstractExpresion* maybeList = cur->hijos[0];
        if(maybeList && maybeList->tag && strcmp(maybeList->tag, "Instrucciones")==0 && maybeList->numHijos==1){
            AbstractExpresion* innerBlock = maybeList->hijos[0];
            if(innerBlock && innerBlock->tag && strcmp(innerBlock->tag, "Bloque")==0){
                cur = innerBlock; /* saltar */
                continue;
            }
        }
        break;
    }
    n = cur;
    sb_append(sb, "%*s%s(line:%d,col:%d,hijos:%zu)\n", depth*2, "", n->tag?n->tag:"?", n->linea, n->columna, n->numHijos);
    for(size_t i=0;i<n->numHijos;i++) dumpTextRec(n->hijos[i], depth+1, sb);
}

char* dumpASTText(AbstractExpresion* root){ SB sb; sb_init(&sb); dumpTextRec(root,0,&sb); return sb.buf; }

static void dumpDotRec(AbstractExpresion* n, SB* sb, int* idCounter){
    if(!n) return;
    AbstractExpresion* cur = n;
    while(cur && cur->tag && strcmp(cur->tag, "Bloque")==0 && cur->numHijos==1){
        AbstractExpresion* maybeList = cur->hijos[0];
        if(maybeList && maybeList->tag && strcmp(maybeList->tag, "Instrucciones")==0 && maybeList->numHijos==1){
            AbstractExpresion* innerBlock = maybeList->hijos[0];
            if(innerBlock && innerBlock->tag && strcmp(innerBlock->tag, "Bloque")==0){
                cur = innerBlock; continue;
            }
        }
        break;
    }
    n = cur;
    int my = (*idCounter)++;
    sb_append(sb, "  node%d [label=\"%s\\n(%d:%d)\"];\n", my, n->tag?n->tag:"?", n->linea, n->columna);
    for(size_t i=0;i<n->numHijos;i++){
        int childStart = *idCounter;
        dumpDotRec(n->hijos[i], sb, idCounter);
        sb_append(sb, "  node%d -> node%d;\n", my, childStart);
    }
}

char* dumpASTDot(AbstractExpresion* root){ SB sb; sb_init(&sb); sb_append(&sb, "digraph AST {\n  node [shape=box,fontsize=10,fontname=Helvetica];\n"); int c=0; dumpDotRec(root,&sb,&c); sb_append(&sb, "}\n"); return sb.buf; }
