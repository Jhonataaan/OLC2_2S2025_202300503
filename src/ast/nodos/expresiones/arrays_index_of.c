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

static Result interpretArraysIndexOf(AbstractExpresion* self, Context* ctx){
    if(self->numHijos != 2) return nuevoErrorResultado();
    AbstractExpresion* arrE = self->hijos[0];
    AbstractExpresion* keyE = self->hijos[1];
    Result arrR = arrE->interpret(arrE, ctx);
    if(arrR.isError) return nuevoErrorResultado();
    if(arrR.tipo != ARRAY || !arrR.esArray || arrR.length < 0){
    registrarError("Semántico", "Primer argumento de Arrays.indexOf debe ser un array", ctx && ctx->ambito? ctx->ambito: "Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    if(!arrR.valor){
    registrarError("Semántico", "Array nulo en Arrays.indexOf", ctx && ctx->ambito? ctx->ambito: "Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    if(arrR.numDims > 1){
    registrarError("Semántico", "Arrays.indexOf solo soporta arrays 1D", ctx && ctx->ambito? ctx->ambito: "Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    Result keyR = keyE->interpret(keyE, ctx);
    if(keyR.isError) return nuevoErrorResultado();
    if(keyR.tipo != arrR.tipoElemento){
    registrarError("Semántico", "Tipo de la clave no coincide con el tipo de los elementos del array", ctx && ctx->ambito? ctx->ambito: "Global", keyE->linea, keyE->columna);
        return nuevoErrorResultado();
    }
    int found = -1;
    Result* items = (Result*)arrR.valor;
    for(int i=0;i<arrR.length;i++){
        Result el = items[i];
        if(el.tipo != arrR.tipoElemento) continue; 
        int eq = 0;
        switch(el.tipo){
            case INT: eq = (*(int*)el.valor) == (*(int*)keyR.valor); break;
            case FLOAT: eq = (*(float*)el.valor) == (*(float*)keyR.valor); break;
            case DOUBLE: eq = (*(double*)el.valor) == (*(double*)keyR.valor); break;
            case CHAR: eq = (*(int*)el.valor) == (*(int*)keyR.valor); break;
            case BOOLEAN: eq = (*(bool*)el.valor) == (*(bool*)keyR.valor); break;
            case STRING: {
                const char* s1 = el.valor? (const char*)el.valor: "null";
                const char* s2 = keyR.valor? (const char*)keyR.valor: "null";
                eq = strcmp(s1, s2)==0; break;
            }
            default: eq = 0; break;
        }
        if(eq){ found = i; break; }
    }
    int* heapIdx = (int*)malloc(sizeof(int));
    if(!heapIdx) return nuevoErrorResultado();
    *heapIdx = found;
    Result r = nuevoValorResultado(heapIdx, INT);
    r.linea = self->linea;
    r.columna = self->columna;
    return r;
}

extern struct YYLTYPE yylloc;
AbstractExpresion* nuevoArraysIndexOfExpresion(AbstractExpresion* arrayExpr, AbstractExpresion* keyExpr){
    AbstractExpresion* n = malloc(sizeof(AbstractExpresion)); if(!n) return NULL;
    buildAbstractExpresion(n, interpretArraysIndexOf);
    n->linea = yylloc.first_line;
    n->columna = yylloc.first_column;
    if(arrayExpr) agregarHijo(n, arrayExpr);
    if(keyExpr) agregarHijo(n, keyExpr);
    setTag(n, "ArraysIndexOf");
    return n;
}
