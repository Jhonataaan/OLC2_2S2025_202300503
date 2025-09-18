#ifndef ASIGNACION_H
#define ASIGNACION_H

#include "ast/AbstractExpresion.h"

typedef struct {
    AbstractExpresion base;
    char* nombre;
} AsignacionExpresion;

Result interpretAsignacionExpresion(AbstractExpresion*, Context*);
AbstractExpresion* nuevoAsignacionExpresion(char* nombre, AbstractExpresion* valorExpr);

#endif
