#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"
#include "parser.tab.h"
#include "bloque.h"

#include <stdlib.h>
#include <string.h>

Result interpretBloqueExpresion(AbstractExpresion* self, Context* context) {
    Context* nuevo = nuevoContext(context);
    if (context && context->ambito) {
        setAmbito(nuevo, context->ambito);
    } else {
        setAmbito(nuevo, "Global");
    }
    if (self->numHijos > 0) {
        return self->hijos[0]->interpret(self->hijos[0], nuevo);
    }
    return nuevoValorResultadoVacio();
}

AbstractExpresion* nuevoBloqueExpresion(AbstractExpresion* listaSentencias) {
    BloqueExpresion* nodo = malloc(sizeof(BloqueExpresion));
    if (!nodo) return NULL;
    buildAbstractExpresion(&nodo->base, interpretBloqueExpresion);
    setTag((AbstractExpresion*)nodo, "Bloque");
    extern struct YYLTYPE yylloc;
    nodo->base.linea = yylloc.first_line;
    nodo->base.columna = yylloc.first_column;
    if (listaSentencias) agregarHijo((AbstractExpresion*)nodo, listaSentencias);
    return (AbstractExpresion*) nodo;
}
