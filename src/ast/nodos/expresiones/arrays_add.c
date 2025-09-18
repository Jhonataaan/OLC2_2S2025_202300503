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

static Result interpretArrayAdd(AbstractExpresion* self, Context* ctx){
    if(self->numHijos != 2) return nuevoErrorResultado();
    AbstractExpresion* arrE = self->hijos[0];
    AbstractExpresion* valE = self->hijos[1];
    Result arrR = arrE->interpret(arrE, ctx);
    if(arrR.isError) return nuevoErrorResultado();
    if(arrR.tipo != ARRAY || !arrR.esArray){
        registrarError("Semántico", "Operador .add requiere un array", ctx && ctx->ambito? ctx->ambito:"Global", arrE->linea, arrE->columna);
        return nuevoErrorResultado();
    }
    if(arrR.numDims != 1){
        registrarError("Semántico", "Array.add solo soporta arrays 1D por ahora", ctx && ctx->ambito? ctx->ambito:"Global", arrE->linea, arrE->columna);
        return nuevoErrorResultado();
    }
    Result valR = valE->interpret(valE, ctx);
    if(valR.isError) return nuevoErrorResultado();
    if(arrR.tipoElemento == NULO){
        arrR.tipoElemento = valR.tipo;
    }
    if(valR.tipo != arrR.tipoElemento){
        registrarError("Semántico", "Tipo del elemento no coincide con el tipo de los elementos del array", ctx && ctx->ambito? ctx->ambito:"Global", valE->linea, valE->columna);
        return nuevoErrorResultado();
    }
    int newLen = arrR.length + 1;
    Result nuevoArr = crearArrayResult(arrR.tipoElemento, newLen);
    if(nuevoArr.isError){ return nuevoErrorResultado(); }
    if(!arrR.valor){ /* array devolver copia */ }
    Result* srcItems = (Result*)arrR.valor;
    Result* dstItems = (Result*)nuevoArr.valor;
    for(int i=0;i<arrR.length;i++){
        dstItems[i] = srcItems[i];
        if(dstItems[i].tipo == STRING && dstItems[i].valor){
            char* orig = (char*)srcItems[i].valor;
            dstItems[i].valor = strdup(orig); 
        }
    }
    dstItems[newLen-1] = valR;
    if(dstItems[newLen-1].tipo == STRING && dstItems[newLen-1].valor){
        char* orig = (char*)valR.valor;
        dstItems[newLen-1].valor = strdup(orig);
    }
    nuevoArr.linea = self->linea;
    nuevoArr.columna = self->columna;
    return nuevoArr;
}

extern struct YYLTYPE yylloc;
AbstractExpresion* nuevoArrayAddExpresion(AbstractExpresion* arrayExpr, AbstractExpresion* elemExpr){
    AbstractExpresion* n = malloc(sizeof(AbstractExpresion)); if(!n) return NULL;
    buildAbstractExpresion(n, interpretArrayAdd);
    n->linea = yylloc.first_line;
    n->columna = yylloc.first_column;
    if(arrayExpr) agregarHijo(n, arrayExpr);
    if(elemExpr) agregarHijo(n, elemExpr);
    setTag(n, "ArrayAdd");
    return n;
}
