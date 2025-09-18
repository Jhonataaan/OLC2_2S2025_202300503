#ifndef MATRIX_ACCESS_H
#define MATRIX_ACCESS_H
#include "ast/AbstractExpresion.h"

AbstractExpresion* nuevoMatrixAccessExpresion(char* id, AbstractExpresion* filaExpr, AbstractExpresion* colExpr);

#endif
