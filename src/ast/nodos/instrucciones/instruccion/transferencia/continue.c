#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"
#include "context/errores.h"
#include "continue.h"

#include <stdlib.h>

static Result interpretContinue(AbstractExpresion* self, Context* context) {
    if (!context) return nuevoErrorResultado();
    if (context->loopDepth <= 0) {
        registrarError("Semántico", "Sentencia continue fuera de un bucle", context->ambito ? context->ambito : "Global", self ? self->linea : 0, self ? self->columna : 0);
        return nuevoErrorResultado();
    }
    Result r = nuevoValorResultadoVacio();
    r.isContinue = true;
    return r;
}

AbstractExpresion* nuevoContinueExpresion(void) {
    ContinueExpresion* nodo = malloc(sizeof(ContinueExpresion));
    if (!nodo) return NULL;
    buildAbstractExpresion(&nodo->base, interpretContinue);
    setTag((AbstractExpresion*)nodo, "Continue");
    #ifdef YYLTYPE_IS_TRIVIAL
    extern struct YYLTYPE yylloc;
    nodo->base.linea = yylloc.first_line;
    nodo->base.columna = yylloc.first_column;
    #endif
    return (AbstractExpresion*)nodo;
}
