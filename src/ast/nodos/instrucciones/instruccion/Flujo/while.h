#ifndef WHILE_H
#define WHILE_H

#include "ast/AbstractExpresion.h"
#include "context/context.h"
#include "context/result.h"

typedef struct {
    AbstractExpresion base; 
} WhileExpresion;

Result interpretWhileExpresion(AbstractExpresion*, Context*);

#endif
