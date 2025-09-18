#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"
#include "context/errores.h"
#include <stdlib.h>
#include <stdio.h>
#include "parser.tab.h"

static Result interpretArrayLength(AbstractExpresion* self, Context* ctx){
    if(self->numHijos != 1) return nuevoErrorResultado();
    AbstractExpresion* arrE = self->hijos[0];
    Result arrR = arrE->interpret(arrE, ctx);
    if(arrR.isError) return nuevoErrorResultado();
    if(arrR.tipo != ARRAY || !arrR.esArray){
        registrarError("Semántico", "Operador .length requiere un array", ctx && ctx->ambito? ctx->ambito:"Global", arrE->linea, arrE->columna);
        return nuevoErrorResultado();
    }
    int* len = (int*)malloc(sizeof(int));
    if(!len) return nuevoErrorResultado();
    if (arrR.shape && arrR.numDims > 0) {
        *len = arrR.shape[0];
    } else {
        *len = arrR.length;
    }
    Result r = nuevoValorResultado(len, INT);
    r.linea = self->linea;
    r.columna = self->columna;
    return r;
}

extern struct YYLTYPE yylloc;
AbstractExpresion* nuevoArrayLengthExpresion(AbstractExpresion* arrayExpr){
    AbstractExpresion* n = malloc(sizeof(AbstractExpresion)); if(!n) return NULL;
    buildAbstractExpresion(n, interpretArrayLength);
    n->linea = yylloc.first_line;
    n->columna = yylloc.first_column;
    if(arrayExpr) agregarHijo(n, arrayExpr);
    setTag(n, "ArrayLength");
    return n;
}
