#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"
#include "ast/nodos/expresiones/expresiones.h"
#include "ast/nodos/expresiones/logicas/logicas.h"
#include "context/errores.h"

#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include "parser.tab.h"

static Result comparar_error(AbstractExpresion* self, Result li, Result rd, Context* context, const char* motivo) {
    char msg[200];
    snprintf(msg, sizeof(msg), "Comparación no válida (%s) entre %s y %s",
             motivo ? motivo : "tipos incompatibles",
             labelTipoDato[li.tipo], labelTipoDato[rd.tipo]);
    registrarError("Semántico", msg,
                   context && context->ambito ? context->ambito : "Global",
                   self->linea, self->columna);
    return nuevoValorResultadoVacio();
}

static Result comparar_igualdad(AbstractExpresion* self, Context* context) {
    ExpresionLenguaje* nodo = (ExpresionLenguaje*) self;
    Result li = calcularResultadoIzquierdo(nodo, context);
    Result rd = calcularResultadoDerecho(nodo, context);

    if (li.tipo == NULO || rd.tipo == NULO) {
        bool* out = malloc(sizeof(bool));
        if (!out) return nuevoValorResultadoVacio();
        *out = (li.tipo == NULO && rd.tipo == NULO);
        return nuevoValorResultado(out, BOOLEAN);
    }

    if (li.isError || rd.isError || !li.valor || !rd.valor) {
        return comparar_error(self, li, rd, context, "operando inválido");
    }

    bool* out = malloc(sizeof(bool));
    if (!out) return nuevoValorResultadoVacio();

    if (li.tipo != rd.tipo) {
        free(out);
        return comparar_error(self, li, rd, context, "tipos distintos");
    }

    switch (li.tipo) {
        case INT:      *out = (*(int*)li.valor) == (*(int*)rd.valor); break;
        case FLOAT:    *out = (*(float*)li.valor) == (*(float*)rd.valor); break;
        case DOUBLE:   *out = (*(double*)li.valor) == (*(double*)rd.valor); break;
        case CHAR:
                       *out = (*(int*)li.valor) == (*(int*)rd.valor); break;
        case BOOLEAN:  *out = (*(bool*)li.valor) == (*(bool*)rd.valor); break;
        case STRING:   {
            free(out);
            registrarError("Semántico", "Para Strings use .equals() en lugar de '=='/ '!='",
                           context && context->ambito ? context->ambito : "Global",
                           self->linea, self->columna);
            return nuevoValorResultadoVacio();
        }
        case ARRAY:    {
            free(out);
            return comparar_error(self, li, rd, context, "tipo no comparable (array)");
        }
        default: {
            free(out);
            return comparar_error(self, li, rd, context, "tipo no comparable");
        }
    }
    return nuevoValorResultado(out, BOOLEAN);
}

static Result comparar_desigualdad(AbstractExpresion* self, Context* context) {
    Result eq = comparar_igualdad(self, context);
    if (!eq.valor || eq.tipo != BOOLEAN) return eq;
    bool* out = malloc(sizeof(bool));
    *out = !(*(bool*)eq.valor);
    return nuevoValorResultado(out, BOOLEAN);
}

AbstractExpresion* nuevoComparacionExpresion(AbstractExpresion* izquierda, AbstractExpresion* derecha) {
    ExpresionLenguaje* n = nuevoExpresionLenguaje(comparar_igualdad, izquierda, derecha);
    extern struct YYLTYPE yylloc;
    n->base.linea = yylloc.first_line;
    n->base.columna = yylloc.first_column;
    setTag((AbstractExpresion*) n, "Igualdad");
    return (AbstractExpresion*) n;
}

AbstractExpresion* nuevoDesigualdadExpresion(AbstractExpresion* izquierda, AbstractExpresion* derecha) {
    ExpresionLenguaje* n = nuevoExpresionLenguaje(comparar_desigualdad, izquierda, derecha);
    extern struct YYLTYPE yylloc;
    n->base.linea = yylloc.first_line;
    n->base.columna = yylloc.first_column;
    setTag((AbstractExpresion*) n, "Desigualdad");
    return (AbstractExpresion*) n;
}