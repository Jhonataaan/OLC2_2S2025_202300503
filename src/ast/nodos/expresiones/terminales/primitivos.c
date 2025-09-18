#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"
#include "primitivos.h"

#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include "parser.tab.h"

Result interpretPrimitivoExpresion(AbstractExpresion* self, Context* context) {
    PrimitivoExpresion* nodo = (PrimitivoExpresion*) self;
    switch (nodo->tipo) {
        case INT: {
            int* valorint = malloc(sizeof(int));
            *valorint = atoi(nodo->valor);
            return nuevoValorResultado((void*) valorint, nodo->tipo);
        }
        case BOOLEAN: {
            bool* valorbool = malloc(sizeof(bool));
            *valorbool = (nodo->valor != NULL && nodo->valor[0] == 'T');
            return nuevoValorResultado((void*) valorbool, nodo->tipo);
        }
        case FLOAT:
            float* valorfloat = malloc(sizeof(float));
            *valorfloat = strtof(nodo->valor, NULL);
            return nuevoValorResultado((void*) valorfloat, nodo->tipo);
        case DOUBLE:
            {
                double* valord = malloc(sizeof(double));
                *valord = strtod(nodo->valor, NULL);
                return nuevoValorResultado((void*) valord, nodo->tipo);
            }
        case STRING:
            return nuevoValorResultado((void*) nodo->valor, nodo->tipo);
        case CHAR: {
            int* valorchar = malloc(sizeof(int));
            int cp = 0;
            if (nodo->valor) {
                if (strncmp(nodo->valor, "cp:", 3) == 0) {
                    cp = atoi(nodo->valor + 3);
                    if (cp < 0) { cp = 0; }
                    if (cp > 0x10FFFF) { cp = 0xFFFD; }
                } else {
                    cp = (unsigned char)nodo->valor[0];
                }
            }
            *valorchar = cp;
            return nuevoValorResultado((void*) valorchar, nodo->tipo);
        }
        case NULO:
            return nuevoValorResultado(NULL, NULO);
        default:
            printf("Tipo de dato primitivo no implementado\n");
    }
    return nuevoValorResultadoVacio();
}

AbstractExpresion* nuevoPrimitivoExpresion(char* v, char tipo) { //, int lengthValor) {
    PrimitivoExpresion* nodo = malloc(sizeof(PrimitivoExpresion));
    if (!nodo) return NULL;
    buildAbstractExpresion(&nodo->base, interpretPrimitivoExpresion);
    setTag((AbstractExpresion*)nodo, "Primitivo");
    extern struct YYLTYPE yylloc;
    nodo->base.linea = yylloc.first_line;
    nodo->base.columna = yylloc.first_column;

    nodo->valor = v;
    nodo->tipo = tipo;
    return (AbstractExpresion*) nodo;
}