#ifndef CONTEXT_H
#define CONTEXT_H

#include "context/definiciones.h"
#include "result.h"

#include <stdio.h>

typedef enum {
    VARIABLE,
    FUNCION,
    STRUCT,
    CONSTANT,
} Clase;

struct Symbol{
    char* nombre;
    void* valor;
    TipoDato tipo;
    Clase clase;
    AbstractExpresion* nodo;
    Symbol* anterior;
};

struct Context {
    int nombre;
    Context* global;
    Context* anterior;
    Symbol* ultimoSymbol;
    FILE* archivo;
    char* ambito;
    bool ambito_es_heap; 
    int switchDepth; 
    int loopDepth;   
    TipoDato currentFunctionReturnType; 
    const char* currentFunctionName;    
    bool functionSawReturn;             
    bool runtimeRecording;              
};

Context* nuevoContext(Context* anterior);
void setAmbito(Context* ctx, const char* nombre);
Symbol* nuevoVariable(char* nombre, void* valor, TipoDato tipo);
Symbol* nuevaFuncion(char* nombre, TipoDato tipo, AbstractExpresion* nodo);
void agregarSymbol(Context* actual, Symbol*);
Symbol* buscarSymbol(Symbol* actual, char* nombre);
Symbol* buscarTablaSimbolos(Context* actual, char* nombre);

//cambiar la lista de symbol con una tabla hash donde la funcion hash esta dada por el nombre del symbol + la linea + columna inicio + columna final + tipo + clase

#endif