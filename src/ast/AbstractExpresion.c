#include "AbstractExpresion.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void agregarHijo(AbstractExpresion* padre, AbstractExpresion* hijo) {
    if (!padre || !hijo) return;

    AbstractExpresion** newarr = realloc(padre->hijos, sizeof(AbstractExpresion*) * (padre->numHijos + 1));
    if (!newarr) {
        perror("realloc");
        exit(EXIT_FAILURE);
    }
    padre->hijos = newarr;
    padre->hijos[padre->numHijos] = hijo;
    padre->numHijos++;
}

/* liberación */
void liberarAST(AbstractExpresion* raiz) {
    if (!raiz) return;
    for (size_t i = 0; i < raiz->numHijos; ++i) {
        liberarAST(raiz->hijos[i]);
    }
    free(raiz->hijos);
    free(raiz);
}

void buildAbstractExpresion(AbstractExpresion* base, Interpret interpretPuntero) {
    //asigna valreso
    base->interpret = interpretPuntero;
    base->hijos = NULL;
    base->numHijos = 0;
    base->linea = 0;
    base->columna = 0;
    base->tag = "?";
}

void setTag(AbstractExpresion* base, const char* tag){ if(base) base->tag = tag ? tag : "?"; }