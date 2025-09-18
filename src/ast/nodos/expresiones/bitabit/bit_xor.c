#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"
#include "ast/nodos/expresiones/expresiones.h"
#include "context/errores.h"

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

static Result interpretBitXor(AbstractExpresion* self, Context* context) {
    ExpresionLenguaje* nodo = (ExpresionLenguaje*) self;
    Result li = calcularResultadoIzquierdo(nodo, context);
    Result rd = calcularResultadoDerecho(nodo, context);

    if (!li.valor || !rd.valor) {
        registrarError("Semántico", "Operación bit a bit '^' con operando NULL",
                       context && context->ambito ? context->ambito : "Global",
                       self->linea, self->columna);
        return nuevoValorResultadoVacio();
    }

    if (li.tipo != INT || rd.tipo != INT) {
        char msg[200];
        snprintf(msg, sizeof(msg),
                 "Operador bit a bit '^' solo admite int (izq=%s, der=%s)",
                 labelTipoDato[li.tipo], labelTipoDato[rd.tipo]);
        registrarError("Semántico", msg,
                       context && context->ambito ? context->ambito : "Global",
                       self->linea, self->columna);
        return nuevoValorResultadoVacio();
    }

    int32_t a = *(int*)li.valor;
    int32_t b = *(int*)rd.valor;
    int* res = malloc(sizeof(int));
    *res = (int32_t)((uint32_t)a ^ (uint32_t)b);
    return nuevoValorResultado(res, INT);
}

AbstractExpresion* nuevoBitXorExpresion(AbstractExpresion* izquierda, AbstractExpresion* derecha) {
    ExpresionLenguaje* n = nuevoExpresionLenguaje(interpretBitXor, izquierda, derecha);
    #ifdef YYLTYPE_IS_TRIVIAL
    extern struct YYLTYPE yylloc;
    n->base.linea = yylloc.first_line;
    n->base.columna = yylloc.first_column;
    #endif
    setTag((AbstractExpresion*)n, "BitXor");
    return (AbstractExpresion*)n;
}
