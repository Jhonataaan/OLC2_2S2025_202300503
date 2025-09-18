#ifndef DECLARACION_CONSTANTE_H
#define DECLARACION_CONSTANTE_H

#include "ast/AbstractExpresion.h"

typedef struct {
    AbstractExpresion base;
    TipoDato tipo;
    char* nombre;
} DeclaracionConstante;

Result interpretDeclaracionConstante(AbstractExpresion*, Context*);
AbstractExpresion* nuevoDeclaracionConstante(TipoDato tipo, char* nombre, AbstractExpresion* expr);

#endif
