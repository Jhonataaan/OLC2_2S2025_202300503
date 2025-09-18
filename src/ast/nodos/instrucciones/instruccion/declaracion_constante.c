#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"
#include "declaracion_constante.h"
#include "context/tablaSimbolos.h"
#include "parser.tab.h" // YYLTYPE, yylloc
#include "context/errores.h"

#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>

Result interpretDeclaracionConstante(AbstractExpresion* nodo, Context* context) {
    DeclaracionConstante* self = (DeclaracionConstante*) nodo;

    if (nodo->numHijos == 0) {
        printf("Una constante debe ser inicializada: '%s'\n", self->nombre);
    {
        char msg[256];
        snprintf(msg, sizeof(msg), "Constante '%s' sin inicializar", self->nombre);
        registrarError("Semántico", msg,
               context && context->ambito ? context->ambito : "Global",
               nodo->linea, nodo->columna);
    }
        return nuevoValorResultadoVacio();
    }
    Result r = nodo->hijos[0]->interpret(nodo->hijos[0], context);
    if (r.tipo == self->tipo || (r.tipo == NULO && self->tipo == STRING)) {
        Symbol* s = nuevoVariable(self->nombre, r.valor, self->tipo);
        s->clase = CONSTANT;
        agregarSymbol(context, s);
        if (context && context->ultimoSymbol != s) {
            char msg[256];
            snprintf(msg, sizeof(msg), "Constante '%s' ya existe", self->nombre);
            registrarError("Semántico", msg,
                           context && context->ambito ? context->ambito : "Global",
                           nodo->linea, nodo->columna);
            return nuevoValorResultadoVacio();
        }
        if (context && context->ultimoSymbol == s) {
            if (context->runtimeRecording) {
                registrarSimbolo(self->nombre, CONSTANT, self->tipo, 0, context->ambito ? context->ambito : "Global", nodo->linea, nodo->columna);
            }
        }
    } else {
        printf("Tipo incompatible al inicializar constante '%s'\n", self->nombre);
    {
        char msg[256];
        snprintf(msg, sizeof(msg), "Tipo incompatible al inicializar constante '%s'", self->nombre);
        registrarError("Semántico", msg,
               context && context->ambito ? context->ambito : "Global",
               nodo->linea, nodo->columna);
    }
    }
    return nuevoValorResultadoVacio();
}

extern struct YYLTYPE yylloc; // provisto por Bison
AbstractExpresion* nuevoDeclaracionConstante(TipoDato tipo, char* nombre, AbstractExpresion* expr) {
    DeclaracionConstante* nodo = malloc(sizeof(DeclaracionConstante));
    if (!nodo) return NULL;
    buildAbstractExpresion(&nodo->base, interpretDeclaracionConstante);
    setTag((AbstractExpresion*)nodo, "Declaracion Const");
    nodo->base.linea = yylloc.first_line;
    nodo->base.columna = yylloc.first_column;
    nodo->tipo = tipo;
    nodo->nombre = nombre;
    if (expr) agregarHijo((AbstractExpresion*)nodo, expr);
    return (AbstractExpresion*) nodo;
}
