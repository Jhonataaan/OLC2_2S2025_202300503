#ifndef RESULT_H
#define RESULT_H

#include <stdbool.h>

typedef enum {
    BOOLEAN,
    CHAR,
    INT,
    FLOAT,
    DOUBLE,
    STRING,
    ARRAY, 
    VOID, 
    NULO,
    TIPO_COUNT
} TipoDato;

extern char* labelTipoDato[];

typedef struct {
    TipoDato tipo;
    void* valor;
    int linea;
    int columna; 
    bool isReturn;
    bool isError; 
    bool isBreak; 
    bool isContinue; 
    bool esArray;          
    TipoDato tipoElemento;
    int length; 
    int numDims;
    int* shape; 
} Result;

TipoDato tipoResultante(Result, Result);

Result nuevoValorResultado(void* valor, TipoDato tipo);

Result nuevoValorResultadoVacio(void);

Result nuevoErrorResultado(void);

Result convertirResultado(Result r, TipoDato destino, bool permitirNarrowing);

Result crearArrayResult(TipoDato tipoElem, int length);

Result crearMatrizResult(TipoDato tipoElem, int filas, int cols);

Result crearMultiArrayResult(TipoDato tipoElem, int numDims, const int* dims);
Result defaultResultForType(TipoDato t);

void freeArrayResult(Result* r);

#endif