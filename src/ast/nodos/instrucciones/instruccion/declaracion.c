#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"
#include "declaracion.h"
#include "context/tablaSimbolos.h"
#include "parser.tab.h" // YYLTYPE, yylloc
#include "context/errores.h"

#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>

Result interpretDeclaracionVariable(AbstractExpresion* nodo, Context* context) {
    DeclaracionVariable* self = (DeclaracionVariable*) nodo;
    
    //se esta definiendo
    if (nodo->numHijos > 0) {
        Result resultado = nodo->hijos[0]->interpret(nodo->hijos[0], context);
        /* Si la expresión ya reportó error, evitar cascada */
        if (resultado.isError) {
            return nuevoErrorResultado();
        }
        /* Inicialización con literal de array: resultado.tipo == ARRAY y self->tipo es el tipo base declarado */
        if (resultado.tipo == ARRAY) {
            /* Inferencia para literal vacío: {} -> tipo declarado */
            if (resultado.length == 0 && resultado.tipoElemento == NULO) {
                resultado.tipoElemento = self->tipo;
            }
            if (resultado.tipoElemento == self->tipo) {
                /* Guardar Result completo en heap y registrar símbolo como ARRAY */
                Result* heapRes = malloc(sizeof(Result));
                if (!heapRes) {
                    registrarError("Semántico", "Memoria insuficiente para array literal", context && context->ambito ? context->ambito : "Global", nodo->linea, nodo->columna);
                    return nuevoValorResultadoVacio();
                }
                *heapRes = resultado; /* copia superficial del struct */
                Symbol* s = nuevoVariable(self->nombre, heapRes, ARRAY);
                agregarSymbol(context, s);
                if (context && context->ultimoSymbol != s) {
                    /* Duplicado */
                    free(heapRes); /* evitar fuga */
                    char msg[256];
                    snprintf(msg, sizeof(msg), "Variable '%s' ya existe", self->nombre);
                    registrarError("Semántico", msg,
                                   context && context->ambito ? context->ambito : "Global",
                                   nodo->linea, nodo->columna);
                    return nuevoValorResultadoVacio();
                }
                if (context && context->ultimoSymbol == s && context->runtimeRecording) {
                    registrarSimbolo(self->nombre, VARIABLE, ARRAY, resultado.numDims, context->ambito ? context->ambito : "Global", nodo->linea, nodo->columna);
                }
                return nuevoValorResultadoVacio();
            } else {
                char msgti[256];
                snprintf(msgti, sizeof(msgti), "Tipos incompatibles en declaración de '%s'", self->nombre);
                registrarError("Semántico", msgti,
                               context && context->ambito ? context->ambito : "Global",
                               nodo->linea, nodo->columna);
                return nuevoValorResultadoVacio();
            }
        }
        if (resultado.tipo == self->tipo || (resultado.tipo == NULO && self->tipo == STRING)) {
            Symbol* s = nuevoVariable(self->nombre, resultado.valor, self->tipo);
            agregarSymbol(context, s);
            if (context && context->ultimoSymbol != s) {
                /* Duplicado: no se insertó */
                char msg[256];
                snprintf(msg, sizeof(msg), "Variable '%s' ya existe", self->nombre);
                registrarError("Semántico", msg,
                               context && context->ambito ? context->ambito : "Global",
                               nodo->linea, nodo->columna);
                return nuevoValorResultadoVacio();
            }
            if (context && context->ultimoSymbol == s && context->runtimeRecording) {
                registrarSimbolo(self->nombre, VARIABLE, self->tipo, 0, context->ambito ? context->ambito : "Global", nodo->linea, nodo->columna);
            }
            return nuevoValorResultadoVacio();
        }
        /* Intentar widening automático */
        Result conv = convertirResultado(resultado, self->tipo, false);
        if (conv.tipo == self->tipo) {
            Symbol* s = nuevoVariable(self->nombre, conv.valor, self->tipo);
            agregarSymbol(context, s);
            if (context && context->ultimoSymbol != s) {
                char msg[256];
                snprintf(msg, sizeof(msg), "Variable '%s' ya existe", self->nombre);
                registrarError("Semántico", msg,
                               context && context->ambito ? context->ambito : "Global",
                               nodo->linea, nodo->columna);
                return nuevoValorResultadoVacio();
            }
            if (context && context->ultimoSymbol == s && context->runtimeRecording) {
                registrarSimbolo(self->nombre, VARIABLE, self->tipo, 0, context->ambito ? context->ambito : "Global", nodo->linea, nodo->columna);
            }
            return nuevoValorResultadoVacio();
        }
    printf("Error tipos incorrectos \n");
    char msgti[256];
    snprintf(msgti, sizeof(msgti), "Tipos incompatibles en declaración de '%s'", self->nombre);
    registrarError("Semántico", msgti,
               context && context->ambito ? context->ambito : "Global",
               nodo->linea, nodo->columna);
    }
    void* defaultPtr = NULL;
    switch (self->tipo) {
        case INT: {
            int* v = malloc(sizeof(int)); *v = 0; defaultPtr = v; break;
        }
        case FLOAT: {
            float* v = malloc(sizeof(float)); *v = 0.0f; defaultPtr = v; break;
        }
        case DOUBLE: {
            double* v = malloc(sizeof(double)); *v = 0.0; defaultPtr = v; break;
        }
        case BOOLEAN: {
            bool* v = malloc(sizeof(bool)); *v = false; defaultPtr = v; break;
        }
        case CHAR: {
            int* v = malloc(sizeof(int)); if (v) *v = 0; defaultPtr = v; break;
        }
        case STRING: {
            defaultPtr = NULL; break;
        }
        case NULO:
        default:
            defaultPtr = NULL; break;
    }
    {
        Symbol* s = nuevoVariable(self->nombre, defaultPtr, self->tipo);
        agregarSymbol(context, s);
        if (context && context->ultimoSymbol != s) {

            if (defaultPtr) free(defaultPtr);
            char msg[256];
            snprintf(msg, sizeof(msg), "Variable '%s' ya existe", self->nombre);
            registrarError("Semántico", msg,
                           context && context->ambito ? context->ambito : "Global",
                           nodo->linea, nodo->columna);
            return nuevoValorResultadoVacio();
        }
        if (context && context->ultimoSymbol == s && context->runtimeRecording) {
            registrarSimbolo(self->nombre, VARIABLE, self->tipo, 0, context->ambito ? context->ambito : "Global", nodo->linea, nodo->columna);
        }
    }
    return nuevoValorResultadoVacio();
}

extern struct YYLTYPE yylloc; // provisto por Bison
AbstractExpresion* nuevoDeclaracionVariables(TipoDato tipo, char* nombre, AbstractExpresion* expresion) {

    DeclaracionVariable* nodo = malloc(sizeof(DeclaracionVariable));
    if (!nodo) return NULL;
    //asignar valores
    buildAbstractExpresion(&nodo->base, interpretDeclaracionVariable);
    setTag((AbstractExpresion*)nodo, "Declaracion variable");
    nodo->base.linea = yylloc.first_line;
    nodo->base.columna = yylloc.first_column;
    nodo->tipo = tipo;
    nodo->nombre = nombre;

    if (expresion) agregarHijo((AbstractExpresion*) nodo, expresion);
    return (AbstractExpresion*) nodo;
}