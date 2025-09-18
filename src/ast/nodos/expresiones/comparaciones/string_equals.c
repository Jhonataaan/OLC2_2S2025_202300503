#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"
#include "context/errores.h"
#include "ast/nodos/expresiones/expresiones.h"

#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdio.h>

static Result interpretStringEquals(AbstractExpresion* self, Context* context) {
    ExpresionLenguaje* nodo = (ExpresionLenguaje*) self;
    Result li = calcularResultadoIzquierdo(nodo, context);
    Result rd = calcularResultadoDerecho(nodo, context);

    if (!li.valor || !rd.valor) {
        registrarError("Semántico", "equals() con operando NULL",
                       context && context->ambito ? context->ambito : "Global",
                       self->linea, self->columna);
        return nuevoValorResultadoVacio();
    }

    if (li.tipo != STRING || rd.tipo != STRING) {
        char msg[200];
        snprintf(msg, sizeof(msg), "equals() solo admite String (izq=%s, der=%s)",
                 labelTipoDato[li.tipo], labelTipoDato[rd.tipo]);
        registrarError("Semántico", msg,
                       context && context->ambito ? context->ambito : "Global",
                       self->linea, self->columna);
        return nuevoValorResultadoVacio();
    }

    bool* out = malloc(sizeof(bool));
    *out = (strcmp((char*)li.valor, (char*)rd.valor) == 0);
    return nuevoValorResultado(out, BOOLEAN);
}

AbstractExpresion* nuevoStringEqualsExpresion(AbstractExpresion* izquierda, AbstractExpresion* derecha) {
    ExpresionLenguaje* n = nuevoExpresionLenguaje(interpretStringEquals, izquierda, derecha);
    #ifdef YYLTYPE_IS_TRIVIAL
    extern struct YYLTYPE yylloc;
    n->base.linea = yylloc.first_line;
    n->base.columna = yylloc.first_column;
    #endif
    setTag((AbstractExpresion*)n, "StringEquals");
    return (AbstractExpresion*)n;
}
