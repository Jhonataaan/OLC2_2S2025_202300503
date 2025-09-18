#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"
#include "context/errores.h"
#include "for.h"

#include <stdlib.h>
#include <string.h>
#include "parser.tab.h"

static void build_node(AbstractExpresion* base, Interpret f) {
    buildAbstractExpresion(base, f);
    setTag(base, "For");
}

Result interpretForExpresion(AbstractExpresion* self, Context* context) {
    if (!self || self->numHijos < 4) return nuevoValorResultadoVacio();
    AbstractExpresion* init = self->hijos[0];     
    AbstractExpresion* cond = self->hijos[1];   
    AbstractExpresion* update = self->hijos[2];   
    AbstractExpresion* cuerpo = self->hijos[3];


    Context* loopCtx = nuevoContext(context);

    if (context && context->ambito && strcmp(context->ambito, "Global") != 0) {
        size_t lp = strlen(context->ambito);
        const char* suf = "::For"; size_t ls = strlen(suf);
        char* amb = (char*)malloc(lp + ls + 1);
        if (amb) { memcpy(amb, context->ambito, lp); memcpy(amb+lp, suf, ls+1); setAmbito(loopCtx, amb); free(amb);}    
    } else {
        setAmbito(loopCtx, "For");
    }
    int prevLoop = loopCtx->loopDepth;
    loopCtx->loopDepth = prevLoop + 1;

    if (init) {
        Result rInit = init->interpret(init, loopCtx);
        if (rInit.isError) { loopCtx->loopDepth = prevLoop; return rInit; }
        if (rInit.isReturn) { loopCtx->loopDepth = prevLoop; return rInit; }
    }

    while (1) {
        /* cond */
        if (cond) {
            Result rCond = cond->interpret(cond, loopCtx);
            if (rCond.isError) { loopCtx->loopDepth = prevLoop; return rCond; }
            if (rCond.tipo != BOOLEAN) {
                registrarError("Semántico", "La condición de for debe ser booleana", context->ambito, self->linea, self->columna);
                loopCtx->loopDepth = prevLoop;
                return nuevoErrorResultado();
            }
            bool v = (*(bool*)rCond.valor);
            if (!v) break;
        }
        else {
            /* continuar */
        }


    Result rBody = cuerpo->interpret(cuerpo, loopCtx);
    if (rBody.isReturn) { loopCtx->loopDepth = prevLoop; return rBody; }
    if (rBody.isBreak) { loopCtx->loopDepth = prevLoop; return nuevoValorResultadoVacio(); }
    if (rBody.isContinue) {

        goto do_update;
    }


do_update:
    if (update) {
        Result rUpd = update->interpret(update, loopCtx);
        if (rUpd.isError) { loopCtx->loopDepth = prevLoop; return rUpd; }
        if (rUpd.isReturn) { loopCtx->loopDepth = prevLoop; return rUpd; }
        }
    }

    loopCtx->loopDepth = prevLoop;
    return nuevoValorResultadoVacio();
}

AbstractExpresion* nuevoForExpresion(AbstractExpresion* init, AbstractExpresion* cond, AbstractExpresion* update, AbstractExpresion* cuerpo) {
    ForExpresion* nodo = malloc(sizeof(ForExpresion));
    if (!nodo) return NULL;
    build_node(&nodo->base, interpretForExpresion);
    extern struct YYLTYPE yylloc;
    nodo->base.linea = yylloc.first_line;
    nodo->base.columna = yylloc.first_column;
    agregarHijo((AbstractExpresion*)nodo, init);
    agregarHijo((AbstractExpresion*)nodo, cond);
    agregarHijo((AbstractExpresion*)nodo, update);
    agregarHijo((AbstractExpresion*)nodo, cuerpo);
    return (AbstractExpresion*)nodo;
}
