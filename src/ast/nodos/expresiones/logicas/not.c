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

static Result not_error(AbstractExpresion* self, Context* context, Result v, const char* msg) {
    char buf[200];
    snprintf(buf, sizeof(buf), "%s (tipo=%s)", msg, labelTipoDato[v.tipo]);
    registrarError("Semántico", buf,
                   context && context->ambito ? context->ambito : "Global",
                   self->linea, self->columna);
    return nuevoValorResultadoVacio();
}

static Result interpretNot(AbstractExpresion* self, Context* context) {
    ExpresionLenguaje* nodo = (ExpresionLenguaje*) self;
    Result v = calcularResultadoIzquierdo(nodo, context);
    if (!v.valor) {
        registrarError("Semántico", "Operador '!' con operando NULL",
                       context && context->ambito ? context->ambito : "Global",
                       self->linea, self->columna);
        return nuevoValorResultadoVacio();
    }
    if (v.tipo != BOOLEAN) {
        return not_error(self, context, v, "Operador '!' requiere boolean");
    }
    bool* out = malloc(sizeof(bool));
    *out = !(*(bool*)v.valor);
    return nuevoValorResultado(out, BOOLEAN);
}

AbstractExpresion* nuevoNotExpresion(AbstractExpresion* expresion) {
    ExpresionLenguaje* n = nuevoExpresionLenguaje(interpretNot, expresion, NULL);
    extern struct YYLTYPE yylloc;
    n->base.linea = yylloc.first_line;
    n->base.columna = yylloc.first_column;
    setTag((AbstractExpresion*)n, "Not");
    return (AbstractExpresion*)n;
}
