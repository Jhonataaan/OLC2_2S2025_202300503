#ifndef MATRIX_NEW_H
#define MATRIX_NEW_H

#include "ast/AbstractExpresion.h"
#include "context/result.h"

typedef struct {
    AbstractExpresion base;
    TipoDato baseTipo; 
    char* id;
    TipoDato newTipo; 
    AbstractExpresion* filasExpr;
    AbstractExpresion* colsExpr;
} MatrixNewDeclaracion;

AbstractExpresion* nuevoMatrixNewDeclaracion(TipoDato baseTipo, char* id, TipoDato newTipo, AbstractExpresion* filasExpr, AbstractExpresion* colsExpr);
Result interpretMatrixNewDeclaracion(AbstractExpresion* self, Context* ctx);
void freeMatrixNewDeclaracion(AbstractExpresion* self);

#endif 
