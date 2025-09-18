#ifndef CAST_H
#define CAST_H

#include "ast/AbstractExpresion.h"

typedef struct {
    AbstractExpresion base;
    TipoDato destino;
} CastExpresion;

Result interpretCastExpresion(AbstractExpresion*, Context*);
AbstractExpresion* nuevoCastExpresion(TipoDato destino, AbstractExpresion* expr);

#endif
