#ifndef CONTINUE_H
#define CONTINUE_H

#include "ast/AbstractExpresion.h"

typedef struct {
    AbstractExpresion base;
} ContinueExpresion;

AbstractExpresion* nuevoContinueExpresion(void);

#endif
