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

static Result interpretDivision(AbstractExpresion* self, Context* context) {
    ExpresionLenguaje* nodo = (ExpresionLenguaje*) self;
    Result izquierda = calcularResultadoIzquierdo(nodo, context);
    Result derecha = calcularResultadoDerecho(nodo, context);

    if (!izquierda.valor || !derecha.valor) {
        printf("Error: división con valor NULL (%s, %s)\n",
               labelTipoDato[izquierda.tipo], labelTipoDato[derecha.tipo]);
        registrarError("Semántico", "División con operando NULL",
                       context && context->ambito ? context->ambito : "Global",
                       self->linea, self->columna);
        return nuevoValorResultadoVacio();
    }

    bool leftNum = (izquierda.tipo == CHAR || izquierda.tipo == INT || izquierda.tipo == FLOAT || izquierda.tipo == DOUBLE);
    bool rightNum = (derecha.tipo == CHAR || derecha.tipo == INT || derecha.tipo == FLOAT || derecha.tipo == DOUBLE);
    if (leftNum && rightNum) {
        TipoDato target = izquierda.tipo > derecha.tipo ? izquierda.tipo : derecha.tipo;
        if (target == CHAR) target = INT;
        Result li = convertirResultado(izquierda, target, false);
        Result rd = convertirResultado(derecha, target, false);

        switch (target) {
            case INT: {
                int divisor = *((int*)rd.valor);
                if (divisor == 0) { 
                    registrarError("Semántico", "División por cero",
                                   context && context->ambito ? context->ambito : "Global",
                                   self->linea, self->columna);
                    return divisionByZeroError(INT);
                }
                int* res = malloc(sizeof(int));
                *res = *((int*)li.valor) / divisor; /* división entera */
                return nuevoValorResultado(res, INT);
            }
            case FLOAT: {
                float divisor = *((float*)rd.valor);
                if (divisor == 0.0f) { 
                    registrarError("Semántico", "División por cero",
                                   context && context->ambito ? context->ambito : "Global",
                                   self->linea, self->columna);
                    return divisionByZeroError(FLOAT);
                }
                float* res = malloc(sizeof(float));
                *res = *((float*)li.valor) / divisor;
                return nuevoValorResultado(res, FLOAT);
            }
            case DOUBLE: {
                double divisor = *((double*)rd.valor);
                if (divisor == 0.0) { 
                    registrarError("Semántico", "División por cero",
                                   context && context->ambito ? context->ambito : "Global",
                                   self->linea, self->columna);
                    return divisionByZeroError(DOUBLE);
                }
                double* res = malloc(sizeof(double));
                *res = *((double*)li.valor) / divisor;
                return nuevoValorResultado(res, DOUBLE);
            }
            default:
                break;
        }
    }

    Operacion op = tablaOperacionesDiv[izquierda.tipo][derecha.tipo];
    if (op == NULL) {
        printf("Operación no soportada para los tipos %s, %s\n",
               labelTipoDato[izquierda.tipo], labelTipoDato[derecha.tipo]);
        registrarError("Semántico", "División no soportada para tipos",
                       context && context->ambito ? context->ambito : "Global",
                       self->linea, self->columna);
        return nuevoValorResultadoVacio();
    }
    return op(izquierda, derecha);
}

Operacion tablaOperacionesDiv[TIPO_COUNT][TIPO_COUNT] = {0};

static Result divisionByZeroError(TipoDato target) {
    printf("Error: división por cero\n");
    switch (target) {
        case INT: { 
            int* v = malloc(sizeof(int)); 
            *v = 0; 
            return nuevoValorResultado(v, INT); 
        }
        case FLOAT: { 
            float* v = malloc(sizeof(float)); 
            *v = 0.0f; 
            return nuevoValorResultado(v, FLOAT); 
        }
        case DOUBLE: { 
            double* v = malloc(sizeof(double)); 
            *v = 0.0; 
            return nuevoValorResultado(v, DOUBLE); 
        }
        default: return nuevoValorResultadoVacio();
    }
}

AbstractExpresion* nuevoDivisionExpresion(AbstractExpresion* izquierda, AbstractExpresion* derecha){
    ExpresionLenguaje* n = nuevoExpresionLenguaje(interpretDivision, izquierda, derecha);
    n->tablaOperaciones = &tablaOperacionesDiv;
    setTag((AbstractExpresion*)n, "Division");
    #ifdef YYLTYPE_IS_TRIVIAL
    extern struct YYLTYPE yylloc;
    n->base.linea = yylloc.first_line;
    n->base.columna = yylloc.first_column;
    #endif
    return (AbstractExpresion*)n;
}
