#ifndef RUNTIME_RUN_H
#define RUNTIME_RUN_H
#include "ast/AbstractExpresion.h"
#include "context/context.h"

void ejecutarPrograma(AbstractExpresion* root, Context* ctx);

#endif
