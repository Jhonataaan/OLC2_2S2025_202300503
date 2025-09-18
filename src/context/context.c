#include "context.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

Context* nuevoContext(Context* anterior) {
    Context* nuevo = malloc(sizeof(Context));
    nuevo->anterior = anterior;
    if (anterior) {
        nuevo->nombre = anterior->nombre + 1;
        nuevo->global = anterior->global;
        nuevo->ambito = NULL; 
        nuevo->ambito_es_heap = false;

    nuevo->switchDepth = anterior->switchDepth;
    nuevo->loopDepth = anterior->loopDepth;
    } else {
        nuevo->global = nuevo;
        nuevo->ambito = strdup("Global");
        nuevo->ambito_es_heap = true;

    nuevo->switchDepth = 0;
    nuevo->loopDepth = 0;
    }
    nuevo->ultimoSymbol = NULL;

    if (anterior) {
        nuevo->currentFunctionReturnType = anterior->currentFunctionReturnType;
        nuevo->currentFunctionName = anterior->currentFunctionName;
        nuevo->functionSawReturn = anterior->functionSawReturn;
        nuevo->runtimeRecording = anterior->runtimeRecording;
    } else {
        nuevo->currentFunctionReturnType = VOID; 
        nuevo->currentFunctionName = NULL;
        nuevo->functionSawReturn = false;
        nuevo->runtimeRecording = true; 
    }

    return nuevo;
}

void setAmbito(Context* ctx, const char* nombre) {
    if (!ctx) return;
    if (ctx->ambito && ctx->ambito_es_heap) { free(ctx->ambito); }
    if (!nombre) { ctx->ambito = NULL; ctx->ambito_es_heap = false; return; }

    if (nombre == (const char*)"Global" || nombre == (const char*)"Bloque") {
        ctx->ambito = (char*)nombre;
        ctx->ambito_es_heap = false;
    } else {
        ctx->ambito = strdup(nombre);
        ctx->ambito_es_heap = true;
    }
}

Symbol* nuevoVariable(char* nombre, void* valor, TipoDato tipo) {
    Symbol* nuevo = malloc(sizeof(Symbol));
    nuevo->nombre = nombre;
    nuevo->valor = valor;
    nuevo->tipo = tipo;
    nuevo->clase = VARIABLE;
    return nuevo;
}

Symbol* nuevaFuncion(char* nombre, TipoDato tipo, AbstractExpresion* nodo) {
    Symbol* nuevo = malloc(sizeof(Symbol));
    nuevo->nombre = nombre;
    nuevo->tipo = tipo;
    nuevo->clase = FUNCION;
    nuevo->nodo = nodo;
    return nuevo;
}

void agregarSymbol(Context* actual, Symbol* symbol) {
    if (buscarSymbol(actual->ultimoSymbol, symbol->nombre)) {
        printf("La variable de nombre '%s' ya existe.\n", symbol->nombre);
        return;
    }
    symbol->anterior = actual->ultimoSymbol;
    actual->ultimoSymbol = symbol;
}

Symbol* buscarSymbol(Symbol* actual, char* nombre) {
    while (actual) {
        if (strcmp(actual->nombre, nombre) == 0) {
            return actual;
        }
        actual = actual->anterior;
    }
    return NULL;
}

Symbol* buscarTablaSimbolos(Context* actual, char* nombre) {
    while (actual) {
        Symbol* symbolEncontrado = buscarSymbol(actual->ultimoSymbol, nombre);
        if (symbolEncontrado) {
            return symbolEncontrado;
        }
        actual = actual->anterior;
    }
    return NULL;
}