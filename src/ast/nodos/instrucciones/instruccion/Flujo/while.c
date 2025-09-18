#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"
#include "context/errores.h"
#include "while.h"

#include <stdlib.h>
#include <string.h>

static void build_node(AbstractExpresion* base, Interpret f) {
    buildAbstractExpresion(base, f);
    setTag(base, "While");
}

Result interpretWhileExpresion(AbstractExpresion* self, Context* context) {
    if (!self || self->numHijos < 2) return nuevoValorResultadoVacio();
    AbstractExpresion* cond = self->hijos[0];
    AbstractExpresion* cuerpo = self->hijos[1];

    Context* loopCtx = nuevoContext(context);
    if (context && context->ambito && strcmp(context->ambito, "Global") != 0) {
        size_t lp = strlen(context->ambito);
        const char* suf = "::While"; size_t ls = strlen(suf);
        char* amb = (char*)malloc(lp + ls + 1);
        if (amb) { memcpy(amb, context->ambito, lp); memcpy(amb+lp, suf, ls+1); setAmbito(loopCtx, amb); free(amb);}    
    } else {
        setAmbito(loopCtx, "While");
    }

    int prevLoop = loopCtx->loopDepth;
    loopCtx->loopDepth = prevLoop + 1;

    while (1) {
        Result rCond = cond->interpret(cond, loopCtx);
        if (rCond.isError) { loopCtx->loopDepth = prevLoop; return rCond; }
        if (rCond.tipo != BOOLEAN) {
            registrarError("Semántico", "La condición de while debe ser booleana", loopCtx->ambito, self->linea, self->columna);
            loopCtx->loopDepth = prevLoop;
            return nuevoErrorResultado();
        }
        bool v = (*(bool*)rCond.valor);
        if (!v) break;

    Result rBody = cuerpo->interpret(cuerpo, loopCtx);
    if (rBody.isReturn) { loopCtx->loopDepth = prevLoop; return rBody; }
    if (rBody.isBreak) { 
        loopCtx->loopDepth = prevLoop; return nuevoValorResultadoVacio();
        }
        if (rBody.isContinue) {

            continue;
        }
    }

    loopCtx->loopDepth = prevLoop;
    return nuevoValorResultadoVacio();
}

AbstractExpresion* nuevoWhileExpresion(AbstractExpresion* condicion, AbstractExpresion* cuerpo) {
    WhileExpresion* nodo = malloc(sizeof(WhileExpresion));
    if (!nodo) return NULL;
    build_node(&nodo->base, interpretWhileExpresion);
    #ifdef YYLTYPE_IS_TRIVIAL
    extern struct YYLTYPE yylloc;
    nodo->base.linea = yylloc.first_line;
    nodo->base.columna = yylloc.first_column;
    #endif
    if (condicion) agregarHijo((AbstractExpresion*)nodo, condicion);
    if (cuerpo) agregarHijo((AbstractExpresion*)nodo, cuerpo);
    return (AbstractExpresion*)nodo;
}
