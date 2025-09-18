#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"
#include "if.h"
#include "context/errores.h"
#include "parser.tab.h" // YYLTYPE, yylloc

#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>


Result interpretIfExpresion(AbstractExpresion* self, Context* context) {
    //nuevo env
    Context* nuevoContexto = nuevoContext(context);
    // Ambito del bloque if: '<padre>::If' o 'If' si top-level
    const char* padre = (context && context->ambito) ? context->ambito : NULL;
    char* amb = NULL;
    if (!padre || strcmp(padre, "Global") == 0) {
        amb = strdup("If");
    } else {
        size_t lp = strlen(padre);
        const char* suf = "::If";
        size_t ls = strlen(suf);
        amb = (char*)malloc(lp + ls + 1);
        if (amb) { memcpy(amb, padre, lp); memcpy(amb+lp, suf, ls+1); }
    }
    if (amb) { setAmbito(nuevoContexto, amb); free(amb); }
    IfExpresion* nodo = (IfExpresion*) self;
    //todavia contexto anterior
    Result result = self->hijos[0]->interpret(self->hijos[0], context);
    
    if (result.isError) {
        return nuevoErrorResultado();
    }

    if (result.tipo == BOOLEAN) {
        if (*((bool*) result.valor)) {
            //bloque de instrucciones verdadero
            return self->hijos[1]->interpret(self->hijos[1], nuevoContexto);
        } else if (nodo->isElse) {
            //nuevo contexto para else: '<padre>::Else' o 'Else'
            Context* nuevoElse = nuevoContext(context);
            const char* padre2 = (context && context->ambito) ? context->ambito : NULL;
            char* amb2 = NULL;
            if (!padre2 || strcmp(padre2, "Global") == 0) {
                amb2 = strdup("Else");
            } else {
                size_t lp2 = strlen(padre2);
                const char* suf2 = "::Else";
                size_t ls2 = strlen(suf2);
                amb2 = (char*)malloc(lp2 + ls2 + 1);
                if (amb2) { memcpy(amb2, padre2, lp2); memcpy(amb2+lp2, suf2, ls2+1); }
            }
            if (amb2) { setAmbito(nuevoElse, amb2); free(amb2); }
            return self->hijos[2]->interpret(self->hijos[2], nuevoElse);
        } else if (nodo->isElseif) {
            // encadenar else-if: evaluar el siguiente if/elseif
            return self->hijos[2]->interpret(self->hijos[2], context);
        }
    } else {
        char msg[256];
        snprintf(msg, sizeof(msg), "Condición de if debe ser booleana, recibió %s", labelTipoDato[result.tipo]);
        registrarError("Semántico", msg,
                       context && context->ambito ? context->ambito : "Global",
                       self->linea, self->columna);
        return nuevoErrorResultado();
    }
    return nuevoValorResultadoVacio();
}

AbstractExpresion* nuevoIfExpresion(AbstractExpresion* expresion, AbstractExpresion* bloqueTrue) {
    //reservar el espacio en memoria y obtener el puntero a este
    IfExpresion* nodo = malloc(sizeof(IfExpresion));
    if (!nodo) return NULL;
    //asignar valores
    buildAbstractExpresion(&nodo->base, interpretIfExpresion);
    setTag((AbstractExpresion*)nodo, "If");
    extern struct YYLTYPE yylloc;
    nodo->base.linea = yylloc.first_line;
    nodo->base.columna = yylloc.first_column;
    nodo->isElse = false;
    nodo->isElseif = false;

    agregarHijo((AbstractExpresion*) nodo, expresion);
    agregarHijo((AbstractExpresion*) nodo, bloqueTrue);

    return (AbstractExpresion*) nodo;
}

AbstractExpresion* nuevoIfElseExpresion(AbstractExpresion* expresion, AbstractExpresion* bloqueTrue, AbstractExpresion* bloqueFalse) {

    IfExpresion* nodo = malloc(sizeof(IfExpresion));
    if (!nodo) return NULL;

    buildAbstractExpresion(&nodo->base, interpretIfExpresion);
    setTag((AbstractExpresion*)nodo, "IfElse");
    extern struct YYLTYPE yylloc;
    nodo->base.linea = yylloc.first_line;
    nodo->base.columna = yylloc.first_column;
    nodo->isElse = true;
    nodo->isElseif = false;

    agregarHijo((AbstractExpresion*) nodo, expresion);
    agregarHijo((AbstractExpresion*) nodo, bloqueTrue);
    agregarHijo((AbstractExpresion*) nodo, bloqueFalse);
    return (AbstractExpresion*) nodo;
}

AbstractExpresion* nuevoElseIfExpresion(AbstractExpresion* expresion, AbstractExpresion* bloqueTrue, AbstractExpresion* IfExpresionSiguiente) {

    IfExpresion* nodo = malloc(sizeof(IfExpresion));
    if (!nodo) return NULL;

    buildAbstractExpresion(&nodo->base, interpretIfExpresion);
    setTag((AbstractExpresion*)nodo, "ElseIf");
    extern struct YYLTYPE yylloc;
    nodo->base.linea = yylloc.first_line;
    nodo->base.columna = yylloc.first_column;
    nodo->isElse = false;
    nodo->isElseif = true;

    agregarHijo((AbstractExpresion*) nodo, expresion);
    agregarHijo((AbstractExpresion*) nodo, bloqueTrue);
    agregarHijo((AbstractExpresion*) nodo, IfExpresionSiguiente);
    return (AbstractExpresion*) nodo;
}