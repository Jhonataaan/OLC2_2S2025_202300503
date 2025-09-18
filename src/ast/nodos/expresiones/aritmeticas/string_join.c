#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"
#include "context/errores.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdbool.h>
#include "parser.tab.h"

typedef struct JoinGuardNode { const AbstractExpresion* node; struct JoinGuardNode* next; } JoinGuardNode;
static JoinGuardNode* joinGuards = NULL;
static bool joinGuarded(const AbstractExpresion* n){ for(JoinGuardNode* it=joinGuards; it; it=it->next) if(it->node==n) return true; return false; }
static void markJoinGuard(const AbstractExpresion* n){ JoinGuardNode* g = (JoinGuardNode*)malloc(sizeof(JoinGuardNode)); if(!g) return; g->node=n; g->next=joinGuards; joinGuards=g; }
static bool joinGlobalErrorEmitted = false;
static void joinReportErrorOnce(const char* msg, Context* ctx, int linea, int columna){
    if(joinGlobalErrorEmitted) return; /* suprimir subsecuentes */
    registrarError("Semántico", msg, ctx && ctx->ambito? ctx->ambito: "Global", linea, columna);
    joinGlobalErrorEmitted = true;
}

void resetJoinErrorFlag(void){
    joinGlobalErrorEmitted = false;
}

static Result interpretStringJoinVariadic(AbstractExpresion* self, Context* ctx){
    if(joinGuarded(self)) return nuevoErrorResultado(); 
    if(self->numHijos < 2) return nuevoErrorResultado();
    AbstractExpresion* delimExpr = self->hijos[0];
    AbstractExpresion* lista = self->hijos[1]; /* ListaExpresiones */
    Result d = delimExpr->interpret(delimExpr, ctx);
    if(d.isError) return nuevoErrorResultado();
    if(d.tipo != STRING){
        if(!joinGuarded(self)){
            joinReportErrorOnce("Delimiter de String.join debe ser STRING", ctx, delimExpr->linea, delimExpr->columna);
            markJoinGuard(self);
        }
        return nuevoErrorResultado();
    }
    char* delim = (char*)d.valor; if(!delim) delim = "null"; /* tratamos null como literal 'null' */
    size_t totalLen = 0; int count = (int)lista->numHijos;
    if(count==0){ return nuevoValorResultado(strdup(""), STRING); }
    if(count==1){
        Result maybe = lista->hijos[0]->interpret(lista->hijos[0], ctx);
        if(maybe.isError) return nuevoErrorResultado();
        if(maybe.tipo==ARRAY && maybe.esArray && maybe.tipoElemento==STRING){
            Result arrRes = maybe; Result* items=(Result*)arrRes.valor; size_t delimLen=strlen(delim);
            if(arrRes.length==0) return nuevoValorResultado(strdup(""), STRING);
            for(int i=0;i<arrRes.length;i++){ char* s = items[i].tipo==STRING && items[i].valor? (char*)items[i].valor: (char*)"null"; totalLen += strlen(s); if(i < arrRes.length-1) totalLen += delimLen; }
            char* out = (char*)malloc(totalLen+1); if(!out) return nuevoErrorResultado(); size_t pos=0;
            for(int i=0;i<arrRes.length;i++){ char* s= items[i].tipo==STRING && items[i].valor? (char*)items[i].valor: (char*)"null"; size_t l=strlen(s); memcpy(out+pos,s,l); pos+=l; if(i < arrRes.length-1){ memcpy(out+pos,delim,delimLen); pos+=delimLen; } }
            out[pos]='\0'; return nuevoValorResultado(out, STRING);
        } else if (maybe.tipo==STRING){
            char* s = maybe.valor? strdup((char*)maybe.valor): strdup("null");
            return nuevoValorResultado(s, STRING);
        } else {
            if(!joinGuarded(self)){
                joinReportErrorOnce("Argumento único de String.join debe ser String o String[]", ctx, lista->hijos[0]->linea, lista->hijos[0]->columna);
                markJoinGuard(self);
            }
            return nuevoErrorResultado();
        }
    }
    char** partes = (char**)malloc(sizeof(char*)*(size_t)count);
    if(!partes) return nuevoErrorResultado();
    bool error=false; size_t delimLen = strlen(delim);
    for(int i=0;i<count;i++){
        Result r = lista->hijos[i]->interpret(lista->hijos[i], ctx);
        if(r.isError){ error=true; break; }
        if(r.tipo != STRING){
            if(!joinGuarded(self)){
                joinReportErrorOnce("Todos los argumentos de String.join variádico deben ser STRING", ctx, lista->hijos[i]->linea, lista->hijos[i]->columna);
                markJoinGuard(self);
            }
            error=true; break;
        }
        char* s = (char*)r.valor; if(!s) s = "null";
        partes[i] = strdup(s);
        if(!partes[i]){ error=true; break; }
        totalLen += strlen(partes[i]);
        if(i < count-1) totalLen += delimLen; 
    }
    if(error){
        for(int i=0;i<count;i++) if(partes[i]) free(partes[i]);
        free(partes); return nuevoErrorResultado();
    }
    char* out = (char*)malloc(totalLen + 1);
    if(!out){
        for(int i=0;i<count;i++) if(partes[i]) free(partes[i]);
        free(partes); return nuevoErrorResultado();
    }
    size_t pos=0;
    for(int i=0;i<count;i++){
        size_t l = strlen(partes[i]); memcpy(out+pos, partes[i], l); pos+=l;
        if(i < count-1){ memcpy(out+pos, delim, delimLen); pos += delimLen; }
    }
    out[pos]='\0';
    for(int i=0;i<count;i++) free(partes[i]);
    free(partes);
    return nuevoValorResultado(out, STRING);
}


AbstractExpresion* nuevoStringJoinVariadic(AbstractExpresion* delimExpr, AbstractExpresion* listaArgs){
    AbstractExpresion* n = malloc(sizeof(AbstractExpresion)); if(!n) return NULL;
    buildAbstractExpresion(n, interpretStringJoinVariadic);
    if(delimExpr) agregarHijo(n, delimExpr);
    if(listaArgs) agregarHijo(n, listaArgs);
    setTag(n, "StringJoinVariadic");
    extern struct YYLTYPE yylloc;
    n->linea = yylloc.first_line;
    n->columna = yylloc.first_column;
    return n;
}

