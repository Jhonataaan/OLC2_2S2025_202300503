#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"
#include "funcion.h"
#include "context/tablaSimbolos.h"
#include "parser.tab.h" // YYLTYPE, yylloc
#include "context/errores.h"

#include <stdlib.h>
#include <stdio.h>

Result interpretFuncionExpresion(AbstractExpresion* nodo, Context* context) {
    FuncionExpresion* self = (FuncionExpresion*) nodo;

    Symbol* s = nuevaFuncion(self->nombre, self->tipo, &self->base);
    agregarSymbol(context, s);
    if (context && context->ultimoSymbol != s) {
        char msg[256];
        snprintf(msg, sizeof(msg), "Función '%s' ya existe", self->nombre);
        registrarError("Semántico", msg,
                       context && context->ambito ? context->ambito : "Global",
                       nodo->linea, nodo->columna);
        return nuevoValorResultadoVacio();
    }
    if (context && context->ultimoSymbol == s) {
    registrarSimbolo(self->nombre, FUNCION, self->tipo, 0, context->ambito ? context->ambito : "Global", nodo->linea, nodo->columna);
    }
    return nuevoValorResultadoVacio();
}

extern struct YYLTYPE yylloc;
AbstractExpresion* nuevoFuncionExpresion(TipoDato tipoDato, char* nombre, AbstractExpresion* ListaParametros, AbstractExpresion* bloque) {

    FuncionExpresion* nodo = malloc(sizeof(FuncionExpresion));
    if (!nodo) return NULL;

    buildAbstractExpresion(&nodo->base, interpretFuncionExpresion);
        setTag((AbstractExpresion*)nodo, "Funcion");
    nodo->base.linea = yylloc.first_line;
    nodo->base.columna = yylloc.first_column;
    nodo->nombre = nombre;
    nodo->tipo = tipoDato;
    nodo->esPublic = 0;
    nodo->esStatic = 0;

    if (ListaParametros) agregarHijo((AbstractExpresion*) nodo, ListaParametros);
    agregarHijo((AbstractExpresion*) nodo, bloque);
    
    return (AbstractExpresion*) nodo;
}