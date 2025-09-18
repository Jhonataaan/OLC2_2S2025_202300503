#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"
#include "cast.h"

#include <stdlib.h>
#include "parser.tab.h"

Result interpretCastExpresion(AbstractExpresion* self, Context* context) {
    CastExpresion* nodo = (CastExpresion*) self;
    Result r = self->hijos[0]->interpret(self->hijos[0], context);
    return convertirResultado(r, nodo->destino, true);
}

AbstractExpresion* nuevoCastExpresion(TipoDato destino, AbstractExpresion* expr) {
    CastExpresion* nodo = malloc(sizeof(CastExpresion));
    if (!nodo) return NULL;
    buildAbstractExpresion(&nodo->base, interpretCastExpresion);
    setTag((AbstractExpresion*)nodo, "Cast");
    extern struct YYLTYPE yylloc;
    nodo->base.linea = yylloc.first_line;
    nodo->base.columna = yylloc.first_column;
    nodo->destino = destino;
    if (expr) agregarHijo((AbstractExpresion*)nodo, expr);
    return (AbstractExpresion*) nodo;
}
