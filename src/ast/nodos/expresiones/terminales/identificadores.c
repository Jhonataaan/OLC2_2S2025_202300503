#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"
#include "context/errores.h"
#include "identificadores.h"

#include <stdlib.h>
#include <stdio.h>
#include "parser.tab.h"

Result interpretIdentificadorExpresion(AbstractExpresion* self, Context* context) {
    IdentificadorExpresion* nodo = (IdentificadorExpresion*) self;
    Symbol* valorEncontrado = buscarTablaSimbolos(context, nodo->nombre);
    if (valorEncontrado) {
        if (valorEncontrado->tipo == ARRAY) {
            Result* arrRes = (Result*)valorEncontrado->valor;
            if (arrRes && arrRes->esArray) {
                return *arrRes;
            } else {
                char msg[128]; snprintf(msg, sizeof(msg), "Símbolo '%s' no contiene un array válido", nodo->nombre);
                registrarError("Semántico", msg, context && context->ambito ? context->ambito : "Global", self->linea, self->columna);
                return nuevoErrorResultado();
            }
        }
        return nuevoValorResultado(valorEncontrado->valor, valorEncontrado->tipo);
    }
    printf("El identificador no existe %s\n", nodo->nombre);
    char msg[256]; snprintf(msg, sizeof(msg), "Identificador no declarado '%s'", nodo->nombre);
    registrarError("Semántico", msg, context && context->ambito ? context->ambito : "Global", self->linea, self->columna);
    return nuevoErrorResultado();
}

AbstractExpresion* nuevoIdentificadorExpresion(char* nombre) {
    IdentificadorExpresion* nodo = malloc(sizeof(IdentificadorExpresion));
    if (!nodo) return NULL;
    buildAbstractExpresion(&nodo->base, interpretIdentificadorExpresion);
    setTag((AbstractExpresion*)nodo, "Identificador");
    extern struct YYLTYPE yylloc;
    nodo->base.linea = yylloc.first_line;
    nodo->base.columna = yylloc.first_column;

    nodo->nombre = nombre;
    return (AbstractExpresion*) nodo;
}