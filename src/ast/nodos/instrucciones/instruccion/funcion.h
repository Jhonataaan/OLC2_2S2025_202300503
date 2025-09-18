#ifndef FUNCION_H
#define FUNCION_H

#include "ast/AbstractExpresion.h"
#include "context/context.h"
#include "context/result.h"

typedef struct {
    AbstractExpresion base;
    char* nombre;
    TipoDato tipo;
    unsigned char esPublic;
    unsigned char esStatic;
} FuncionExpresion;

Result interpretFuncionExpresion(AbstractExpresion*, Context*);

#endif