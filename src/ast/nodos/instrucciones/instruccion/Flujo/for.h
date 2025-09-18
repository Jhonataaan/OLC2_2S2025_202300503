#ifndef FOR_H
#define FOR_H

#include "ast/AbstractExpresion.h"
#include "context/context.h"
#include "context/result.h"

typedef struct {
    AbstractExpresion base;
} ForExpresion;

Result interpretForExpresion(AbstractExpresion* self, Context* context);

#endif
