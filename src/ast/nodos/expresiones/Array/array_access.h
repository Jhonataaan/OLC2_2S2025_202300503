// Acceso a elemento de array: id[expr]
#ifndef ARRAY_ACCESS_H
#define ARRAY_ACCESS_H

#include "ast/AbstractExpresion.h"
#include "context/result.h"

typedef struct ArrayAccessExpresion {
    AbstractExpresion base;
    char* id;            
    AbstractExpresion* indexExpr;
} ArrayAccessExpresion;

AbstractExpresion* nuevoArrayAccessExpresion(char* id, AbstractExpresion* indexExpr);
Result interpretArrayAccessExpresion(AbstractExpresion* self, Context* ctx);

#endif