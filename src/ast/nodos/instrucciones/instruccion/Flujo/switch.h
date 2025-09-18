#ifndef SWITCH_H
#define SWITCH_H

#include "ast/AbstractExpresion.h"
#include "context/context.h"
#include "context/result.h"

typedef struct {
    AbstractExpresion base;
} SwitchExpresion;

typedef struct {
    AbstractExpresion base; 
} CaseExpresion;

typedef struct {
    AbstractExpresion base; 
} ListaCasosExpresion;

Result interpretSwitchExpresion(AbstractExpresion*, Context*);

#endif
