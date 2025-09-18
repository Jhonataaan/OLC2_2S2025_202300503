#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"
#include "listaArgumentos.h"

#include <stdlib.h>
#include "parser.tab.h"

/* Result interpretListaParametros(AbstractExpresion* self, Context* context) {
    return nuevoValorResultadoVacio();
} */

AbstractExpresion* nuevoListaParametros() {
    //reservar el espacio en memoria y obtener el puntero a este
    ListaParametros* nodo = malloc(sizeof(ListaParametros));
    if (!nodo) return NULL;
    //asignar valores
    buildAbstractExpresion(&nodo->base, NULL);
    setTag((AbstractExpresion*)nodo, "ListaParametros");
    extern struct YYLTYPE yylloc;
    nodo->base.linea = yylloc.first_line;
    nodo->base.columna = yylloc.first_column;

    return (AbstractExpresion*) nodo;
}