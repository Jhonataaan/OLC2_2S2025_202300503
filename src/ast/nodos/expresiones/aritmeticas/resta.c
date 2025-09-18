#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"
#include "aritmeticas.h"
#include "ast/nodos/expresiones/expresiones.h"

#include <stdlib.h>
#include <stdio.h>
#include "parser.tab.h"

static Result interpretResta(AbstractExpresion* self, Context* context) {
    ExpresionLenguaje* nodo = (ExpresionLenguaje*) self;
    Result izquierda = calcularResultadoIzquierdo(nodo, context);
    Result derecha = calcularResultadoDerecho(nodo, context);

    bool leftNum = (izquierda.tipo == CHAR || izquierda.tipo == INT || izquierda.tipo == FLOAT || izquierda.tipo == DOUBLE);
    bool rightNum = (derecha.tipo == CHAR || derecha.tipo == INT || derecha.tipo == FLOAT || derecha.tipo == DOUBLE);
    if (leftNum && rightNum) {
        bool bothChar = (izquierda.tipo == CHAR && derecha.tipo == CHAR);
        TipoDato target = izquierda.tipo > derecha.tipo ? izquierda.tipo : derecha.tipo;
        if (target == CHAR) target = INT; /* evita pasar CHAR al switch */
        Result li = convertirResultado(izquierda, target, false);
        Result rd = convertirResultado(derecha, target, false);
        switch (target) {
            case INT: {
                int* tmp = malloc(sizeof(int));
                *tmp = *((int*)li.valor) - *((int*)rd.valor);
                if (bothChar) { 
                    int* cp = malloc(sizeof(int));
                    int v = *tmp;
                    if (v < 0) { v = 0; }
                    if (v > 0x10FFFF) { v = 0xFFFD; }
                    *cp = v;
                    free(tmp);
                    return nuevoValorResultado(cp, CHAR);
                }
                return nuevoValorResultado(tmp, INT);
            }
            case FLOAT: {
                float* res = malloc(sizeof(float));
                *res = *((float*)li.valor) - *((float*)rd.valor);
                return nuevoValorResultado(res, FLOAT);
            }
            case DOUBLE: {
                double* res = malloc(sizeof(double));
                *res = *((double*)li.valor) - *((double*)rd.valor);
                return nuevoValorResultado(res, DOUBLE);
            }
            default: break;
        }
    }

    Operacion op = tablaOperacionesResta[izquierda.tipo][derecha.tipo];
    if (op == NULL) {
        printf("Operación no soportada para los tipos %s, %s\n",
               labelTipoDato[izquierda.tipo], labelTipoDato[derecha.tipo]);
        return nuevoValorResultadoVacio();
    }
    return op(izquierda, derecha);
}

Result restaIntInt(Result izquierda, Result derecha) {
    int* res = malloc(sizeof(int));
    *res = *((int*)izquierda.valor) - *((int*)derecha.valor);
    return nuevoValorResultado(res, INT);
}

Result restaFloatFloat(Result izquierda, Result derecha) {
    float* res = malloc(sizeof(float));
    *res = *((float*)izquierda.valor) - *((float*)derecha.valor);
    return nuevoValorResultado(res, FLOAT);
}

Result restaIntFloat(Result izquierda, Result derecha) {
    float* res = malloc(sizeof(float));
    *res = *((int*)izquierda.valor) - *((float*)derecha.valor);
    return nuevoValorResultado(res, FLOAT);
}

Result restaFloatInt(Result izquierda, Result derecha) {
    float* res = malloc(sizeof(float));
    *res = *((float*)izquierda.valor) - *((int*)derecha.valor);
    return nuevoValorResultado(res, FLOAT);
}

Operacion tablaOperacionesResta[TIPO_COUNT][TIPO_COUNT] = {
    [INT][INT] = restaIntInt,
    [FLOAT][FLOAT] = restaFloatFloat,
    [INT][FLOAT] = restaIntFloat,
    [FLOAT][INT] = restaFloatInt,
};

//builders.h
AbstractExpresion* nuevoRestaExpresion(AbstractExpresion* izquierda, AbstractExpresion* derecha) {
    ExpresionLenguaje* restaExpresion = nuevoExpresionLenguaje(interpretResta, izquierda, derecha);
    restaExpresion->tablaOperaciones = &tablaOperacionesResta;
    setTag((AbstractExpresion*)restaExpresion, "Resta");
    extern struct YYLTYPE yylloc;
    ((AbstractExpresion*)restaExpresion)->linea = yylloc.first_line;
    ((AbstractExpresion*)restaExpresion)->columna = yylloc.first_column;
    return (AbstractExpresion*) restaExpresion;
}