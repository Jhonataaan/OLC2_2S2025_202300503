#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"
#include "aritmeticas.h"
#include "ast/nodos/expresiones/expresiones.h"

#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include "context/errores.h"

static Result interpretModulo(AbstractExpresion* self, Context* context) {
    ExpresionLenguaje* nodo = (ExpresionLenguaje*) self;
    Result izquierda = calcularResultadoIzquierdo(nodo, context);
    Result derecha = calcularResultadoDerecho(nodo, context);

    if (!izquierda.valor || !derecha.valor) {
        printf("Error: módulo con valor NULL (%s, %s)\n",
               labelTipoDato[izquierda.tipo], labelTipoDato[derecha.tipo]);
        registrarError("Semántico", "Módulo con operando NULL",
                       context && context->ambito ? context->ambito : "Global",
                       self->linea, self->columna);
        return nuevoValorResultadoVacio();
    }

    bool leftNum = (izquierda.tipo == CHAR || izquierda.tipo == INT || izquierda.tipo == FLOAT || izquierda.tipo == DOUBLE);
    bool rightNum = (derecha.tipo == CHAR || derecha.tipo == INT || derecha.tipo == FLOAT || derecha.tipo == DOUBLE);
    if (leftNum && rightNum) {

        bool leftIntLike = (izquierda.tipo == CHAR || izquierda.tipo == INT);
        bool rightIntLike = (derecha.tipo == CHAR || derecha.tipo == INT);
        if (leftIntLike && rightIntLike) {
            Result li = convertirResultado(izquierda, INT, false);
            Result rd = convertirResultado(derecha, INT, false);
            int divisor = *((int*)rd.valor);
            if (divisor == 0) {
                printf("Error: módulo por cero\n");
                registrarError("Semántico", "Módulo por cero",
                               context && context->ambito ? context->ambito : "Global",
                               self->linea, self->columna);
                int* v = malloc(sizeof(int)); *v = 0; return nuevoValorResultado(v, INT);
            }
            int* res = malloc(sizeof(int));
            *res = *((int*)li.valor) % divisor;
            return nuevoValorResultado(res, INT);
        }

        TipoDato target = (izquierda.tipo == DOUBLE || derecha.tipo == DOUBLE) ? DOUBLE : FLOAT;
        Result li = convertirResultado(izquierda, target, false);
        Result rd = convertirResultado(derecha, target, false);
        if (target == FLOAT) {
            float b = *((float*)rd.valor);
            if (b == 0.0f) { printf("Error: módulo por cero\n"); registrarError("Semántico", "Módulo por cero",
                               context && context->ambito ? context->ambito : "Global",
                               self->linea, self->columna); float* v = malloc(sizeof(float)); *v = 0.0f; return nuevoValorResultado(v, FLOAT);} 
            float a = *((float*)li.valor);
            float* res = malloc(sizeof(float));
            *res = fmodf(a, b);
            return nuevoValorResultado(res, FLOAT);
        } else {
            double b = *((double*)rd.valor);
            if (b == 0.0) { printf("Error: módulo por cero\n"); registrarError("Semántico", "Módulo por cero",
                               context && context->ambito ? context->ambito : "Global",
                               self->linea, self->columna); double* v = malloc(sizeof(double)); *v = 0.0; return nuevoValorResultado(v, DOUBLE);} 
            double a = *((double*)li.valor);
            double* res = malloc(sizeof(double));
            *res = fmod(a, b);
            return nuevoValorResultado(res, DOUBLE);
        }
    }

    printf("Operación módulo no soportada para los tipos %s, %s\n",
           labelTipoDato[izquierda.tipo], labelTipoDato[derecha.tipo]);
    registrarError("Semántico", "Módulo no soportado para tipos",
                   context && context->ambito ? context->ambito : "Global",
                   self->linea, self->columna);
    return nuevoValorResultadoVacio();
}

AbstractExpresion* nuevoModuloExpresion(AbstractExpresion* izquierda, AbstractExpresion* derecha){
    ExpresionLenguaje* n = nuevoExpresionLenguaje(interpretModulo, izquierda, derecha);
    n->tablaOperaciones = NULL;
    setTag((AbstractExpresion*)n, "Modulo");
    #ifdef YYLTYPE_IS_TRIVIAL
    extern struct YYLTYPE yylloc;
    n->base.linea = yylloc.first_line;
    n->base.columna = yylloc.first_column;
    #endif
    return (AbstractExpresion*)n;
}
