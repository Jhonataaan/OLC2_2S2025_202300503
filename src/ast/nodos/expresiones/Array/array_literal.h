// Array literal { a, b, c }
#ifndef ARRAY_LITERAL_H
#define ARRAY_LITERAL_H

#include "ast/AbstractExpresion.h"
#include "context/result.h"

typedef struct ArrayLiteralExpresion {
    AbstractExpresion base;
    AbstractExpresion* elementos;
} ArrayLiteralExpresion;

AbstractExpresion* nuevoArrayLiteralExpresion(AbstractExpresion* listaElementos);
Result interpretArrayLiteralExpresion(AbstractExpresion* self, Context* ctx);

#endif