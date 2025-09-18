#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"
#include "break.h"
#include "context/errores.h"

#include <stdlib.h>

Result interpretBreakExpresion(AbstractExpresion* self, Context* context) {
    if (!context) {
        return nuevoErrorResultado();
    }
    /* Validar que break solo se use dentro de switch o bucle */
    if (context->switchDepth <= 0 && context->loopDepth <= 0) {
        registrarError("Semántico", "Sentencia break fuera de switch o bucle", context->ambito ? context->ambito : "Global", self ? self->linea : 0, self ? self->columna : 0);
        return nuevoErrorResultado();
    }
    Result r = nuevoValorResultadoVacio();
    r.isBreak = true;
    return r;
}

AbstractExpresion* nuevoBreakExpresion(void) {
    BreakExpresion* nodo = malloc(sizeof(BreakExpresion));
    if (!nodo) return NULL;
    buildAbstractExpresion(&nodo->base, interpretBreakExpresion);
    setTag((AbstractExpresion*)nodo, "Break");
    #ifdef YYLTYPE_IS_TRIVIAL
    extern struct YYLTYPE yylloc;
    nodo->base.linea = yylloc.first_line;
    nodo->base.columna = yylloc.first_column;
    #endif
    return (AbstractExpresion*) nodo;
}
