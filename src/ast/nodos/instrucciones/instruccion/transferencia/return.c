#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"
#include "return.h"
#include "context/errores.h"
#include "parser.tab.h" // YYLTYPE, yylloc

#include <stdlib.h>
#include <stdio.h>

Result interpretReturnExpresion(AbstractExpresion* self, Context* context) {
    if (self->numHijos == 1) {
        Result resultadoReturn = self->hijos[0]->interpret(self->hijos[0], context);
        resultadoReturn.isReturn = true;
        if (context && context->currentFunctionReturnType == VOID && context->currentFunctionName) {
            Symbol* fSym = buscarTablaSimbolos(context, (char*)context->currentFunctionName);
            if (fSym && fSym->clase == FUNCION && fSym->tipo != VOID) {
                context->currentFunctionReturnType = fSym->tipo; /* corregir tracking */
            }
        }
        if (context && context->currentFunctionReturnType != VOID) {
            if (resultadoReturn.tipo != context->currentFunctionReturnType) {
                char msg[256]; snprintf(msg, sizeof(msg), "Tipo de return (%s) difiere del tipo de función '%s' (%s)", labelTipoDato[resultadoReturn.tipo], context->currentFunctionName?context->currentFunctionName:"?", labelTipoDato[context->currentFunctionReturnType]);
                registrarError("Semántico", msg, context && context->ambito ? context->ambito : "Global", self->linea, self->columna);
            }
        } else if (context && context->currentFunctionReturnType == VOID && resultadoReturn.tipo != NULO && resultadoReturn.tipo != VOID) {
            char msg[256]; snprintf(msg, sizeof(msg), "Return con valor en función void '%s'", context->currentFunctionName?context->currentFunctionName:"?");
            registrarError("Semántico", msg, context && context->ambito ? context->ambito : "Global", self->linea, self->columna);
        }
        if (context) context->functionSawReturn = true;
        return resultadoReturn;
    } else {
        Result resultadoVacio = nuevoValorResultadoVacio();
        resultadoVacio.isReturn = true;
        if (context && context->currentFunctionReturnType == VOID && context->currentFunctionName) {
            Symbol* fSym = buscarTablaSimbolos(context, (char*)context->currentFunctionName);
            if (fSym && fSym->clase == FUNCION && fSym->tipo != VOID) {
                context->currentFunctionReturnType = fSym->tipo;
            }
        }
        if (context && context->currentFunctionReturnType != VOID) {
            char msg[256]; snprintf(msg, sizeof(msg), "Return vacío en función no-void '%s'", context->currentFunctionName?context->currentFunctionName:"?");
            registrarError("Semántico", msg, context && context->ambito ? context->ambito : "Global", self->linea, self->columna);
        }
        if (context) context->functionSawReturn = true;
        return resultadoVacio;
    }
}

AbstractExpresion* nuevoReturnExpresion(AbstractExpresion* expresion) {

    ReturnExpresion* nodo = malloc(sizeof(ReturnExpresion));
    if (!nodo) return NULL;

    buildAbstractExpresion(&nodo->base, interpretReturnExpresion);
        setTag((AbstractExpresion*)nodo, "Return");
    extern struct YYLTYPE yylloc;
    nodo->base.linea = yylloc.first_line;
    nodo->base.columna = yylloc.first_column;

    if (expresion) agregarHijo((AbstractExpresion*) nodo, expresion);
    
    return (AbstractExpresion*) nodo;
}