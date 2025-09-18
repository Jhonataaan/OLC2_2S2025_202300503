#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"
#include "context/errores.h"
#include "ast/nodos/expresiones/expresiones.h"

#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>
#include "parser.tab.h"

static bool tipos_ok(TipoDato t) { return (t == INT || t == FLOAT || t == DOUBLE || t == CHAR); }

static Result rel_error(AbstractExpresion* self, Context* context, Result li, Result rd, const char* msg) {
    char buf[220];
    snprintf(buf, sizeof(buf), "%s (izq=%s, der=%s)", msg, labelTipoDato[li.tipo], labelTipoDato[rd.tipo]);
    registrarError("Semántico", buf,
                   context && context->ambito ? context->ambito : "Global",
                   self->linea, self->columna);
    return nuevoValorResultadoVacio();
}

static Result interpretMenorIgual(AbstractExpresion* self, Context* context) {
    ExpresionLenguaje* nodo = (ExpresionLenguaje*) self;
    Result li = calcularResultadoIzquierdo(nodo, context);
    Result rd = calcularResultadoDerecho(nodo, context);
    if (!li.valor || !rd.valor) {
        registrarError("Semántico", "Operador relacional con operando NULL",
                       context && context->ambito ? context->ambito : "Global",
                       self->linea, self->columna);
        return nuevoValorResultadoVacio();
    }
    if (!tipos_ok(li.tipo) || !tipos_ok(rd.tipo)) {
        return rel_error(self, context, li, rd, "Operador '<=' solo admite numéricos/char");
    }
    if (li.tipo != rd.tipo) {
        return rel_error(self, context, li, rd, "Comparación '<=' requiere mismo tipo");
    }
    bool* out = malloc(sizeof(bool));
    switch (li.tipo) {
        case DOUBLE: *out = (*(double*)li.valor) <= (*(double*)rd.valor); break;
        case FLOAT:  *out = (*(float*)li.valor)  <= (*(float*)rd.valor);  break;
        case INT:    *out = (*(int*)li.valor)    <= (*(int*)rd.valor);    break;
        case CHAR:   *out = (*(char*)li.valor)   <= (*(char*)rd.valor);   break;
        default: free(out); return nuevoValorResultadoVacio();
    }
    return nuevoValorResultado(out, BOOLEAN);
}

AbstractExpresion* nuevoMenorIgualExpresion(AbstractExpresion* izquierda, AbstractExpresion* derecha) {
    ExpresionLenguaje* n = nuevoExpresionLenguaje(interpretMenorIgual, izquierda, derecha);
    extern struct YYLTYPE yylloc;
    n->base.linea = yylloc.first_line;
    n->base.columna = yylloc.first_column;
    setTag((AbstractExpresion*)n, "MenorIgual");
    return (AbstractExpresion*)n;
}
