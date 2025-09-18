#ifndef ARRAY_NEW_H
#define ARRAY_NEW_H

#include "ast/AbstractExpresion.h"
#include "context/result.h"

#include <stdbool.h>

typedef struct {
    AbstractExpresion base;
    TipoDato baseTipo;
    char* id;
    TipoDato newTipo;
    AbstractExpresion* sizeExpr;
} ArrayNewDeclaracion;

AbstractExpresion* nuevoArrayNewDeclaracion(TipoDato baseTipo, char* id, TipoDato newTipo, AbstractExpresion* sizeExpr);
Result interpretArrayNewDeclaracion(AbstractExpresion* self, Context* ctx);
void freeArrayNewDeclaracion(AbstractExpresion* self);

#endif 
