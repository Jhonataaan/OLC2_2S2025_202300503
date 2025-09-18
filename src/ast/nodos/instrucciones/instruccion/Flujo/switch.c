#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"
#include "context/errores.h"
#include "switch.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

static void build_switch(AbstractExpresion* base, Interpret f){ buildAbstractExpresion(base,f); setTag(base,"Switch"); }
static void build_listacasos(AbstractExpresion* base, Interpret f){ buildAbstractExpresion(base,f); setTag(base,"ListaCasos"); }
static void build_case(AbstractExpresion* base, Interpret f){ buildAbstractExpresion(base,f); setTag(base,"Case"); }

/* Interpretación del switch */
Result interpretSwitchExpresion(AbstractExpresion* self, Context* context) {
    if (!self || self->numHijos < 2) return nuevoValorResultadoVacio();
    AbstractExpresion* expr = self->hijos[0];
    AbstractExpresion* listaCasos = self->hijos[1];
    AbstractExpresion* bloqueDefault = (self->numHijos >= 3) ? self->hijos[2] : NULL;

    Result rExpr = expr->interpret(expr, context);
    if (rExpr.isError) return rExpr;

    if (!(rExpr.tipo == INT || rExpr.tipo == CHAR)) {
        registrarError("Semántico", "switch solo permite tipos int o char", context->ambito, 0, 0);
        return nuevoErrorResultado();
    }

    int prevDepth = context->switchDepth;
    context->switchDepth = prevDepth + 1;

    int startIndex = -1;
    for (size_t i = 0; i < listaCasos->numHijos; ++i) {
        AbstractExpresion* caso = listaCasos->hijos[i];

        if (!caso || caso->numHijos < 1) continue;
        AbstractExpresion* valNode = caso->hijos[0];
        Result rVal = valNode->interpret(valNode, context);
        if (rVal.isError) continue;

        if (rVal.tipo != rExpr.tipo) {
            Result conv = convertirResultado(rVal, rExpr.tipo, false);
            rVal = conv; 
        }

        bool equal = false;
        if (rExpr.tipo == INT && rVal.tipo == INT) {
            equal = (*(int*)rExpr.valor) == (*(int*)rVal.valor);
        } else if (rExpr.tipo == CHAR && rVal.tipo == CHAR) {
            equal = (*(int*)rExpr.valor) == (*(int*)rVal.valor);
        }
        if (equal) { startIndex = (int)i; break; }
    }

    if (startIndex >= 0) {
        for (size_t j = (size_t)startIndex; j < listaCasos->numHijos; ++j) {
            AbstractExpresion* caso = listaCasos->hijos[j];
            AbstractExpresion* bloque = (caso->numHijos >= 2) ? caso->hijos[1] : NULL;

            if (!bloque) continue;
            Result rBloque = bloque->interpret(bloque, context);
            if (rBloque.isReturn) { context->switchDepth = prevDepth; return rBloque; } /* propagar return */
            if (rBloque.isBreak) {
                Result neutral = nuevoValorResultadoVacio();
                context->switchDepth = prevDepth;
                return neutral;
            }
        }
        if (bloqueDefault) {
            Result rDef = bloqueDefault->interpret(bloqueDefault, context);
            if (rDef.isBreak) {
                Result neutral = nuevoValorResultadoVacio();
                context->switchDepth = prevDepth;
                return neutral;
            }
            context->switchDepth = prevDepth;
            return rDef;
        }
        context->switchDepth = prevDepth;
        return nuevoValorResultadoVacio();
    } else if (bloqueDefault) {
        Result rDef = bloqueDefault->interpret(bloqueDefault, context);
        if (rDef.isBreak) {
            /* break en default solo sale del switch */
            Result neutral = nuevoValorResultadoVacio();
            context->switchDepth = prevDepth;
            return neutral;
        }
        context->switchDepth = prevDepth;
        return rDef;
    }
    context->switchDepth = prevDepth;
    return nuevoValorResultadoVacio();
}

/* Builders */
AbstractExpresion* nuevoSwitchExpresion(AbstractExpresion* expr, AbstractExpresion* listaCasos, AbstractExpresion* bloqueDefault) {
    SwitchExpresion* nodo = malloc(sizeof(SwitchExpresion));
    if (!nodo) return NULL;
    build_switch(&nodo->base, interpretSwitchExpresion);
    if (expr) agregarHijo((AbstractExpresion*)nodo, expr);
    if (listaCasos) agregarHijo((AbstractExpresion*)nodo, listaCasos);
    if (bloqueDefault) agregarHijo((AbstractExpresion*)nodo, bloqueDefault);
    return (AbstractExpresion*)nodo;
}

static Result interpretContainer(AbstractExpresion* self, Context* ctx) {
    (void)self; (void)ctx; return nuevoValorResultadoVacio();
}

AbstractExpresion* nuevoListaCasos(void) {
    ListaCasosExpresion* nodo = malloc(sizeof(ListaCasosExpresion));
    if (!nodo) return NULL;
    build_listacasos(&nodo->base, interpretContainer);
    #ifdef YYLTYPE_IS_TRIVIAL
    extern struct YYLTYPE yylloc;
    nodo->base.linea = yylloc.first_line;
    nodo->base.columna = yylloc.first_column;
    #endif
    return (AbstractExpresion*)nodo;
}

static Result interpretCase(AbstractExpresion* self, Context* ctx) {
    (void)self; (void)ctx; return nuevoValorResultadoVacio();
}

AbstractExpresion* nuevoCaseExpresion(AbstractExpresion* valor, AbstractExpresion* bloque) {
    CaseExpresion* nodo = malloc(sizeof(CaseExpresion));
    if (!nodo) return NULL;
    build_case(&nodo->base, interpretCase);
    #ifdef YYLTYPE_IS_TRIVIAL
    extern struct YYLTYPE yylloc;
    nodo->base.linea = yylloc.first_line;
    nodo->base.columna = yylloc.first_column;
    #endif
    if (valor) agregarHijo((AbstractExpresion*)nodo, valor);
    if (bloque) agregarHijo((AbstractExpresion*)nodo, bloque);
    return (AbstractExpresion*)nodo;
}
