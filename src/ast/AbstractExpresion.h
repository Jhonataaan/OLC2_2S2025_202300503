#ifndef ABSTRACT_EXPRESION_H
#define ABSTRACT_EXPRESION_H

#include "context/definiciones.h"
#include "context/result.h"
#include "context/context.h"

#include <stddef.h>

typedef Result (*Interpret)(AbstractExpresion*, Context*);
typedef void (*Graficar)(AbstractExpresion*);

struct AbstractExpresion {
    Interpret interpret;
    AbstractExpresion** hijos;
    size_t numHijos;
    int linea;
    int columna;
    const char* tag;
};

void agregarHijo(AbstractExpresion* padre, AbstractExpresion* hijo);
void liberarAST(AbstractExpresion* raiz);
void buildAbstractExpresion(AbstractExpresion* base, Interpret interpretPuntero);
void setTag(AbstractExpresion* base, const char* tag);

#endif