#ifndef BLOQUE_H
#define BLOQUE_H

#include "ast/AbstractExpresion.h"
#include "context/context.h"
#include "context/result.h"

typedef struct {
    AbstractExpresion base;
} BloqueExpresion;

Result interpretBloqueExpresion(AbstractExpresion*, Context*);
AbstractExpresion* nuevoBloqueExpresion(AbstractExpresion* listaSentencias);

#endif
