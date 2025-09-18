#include "result.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h> 

char* labelTipoDato[TIPO_COUNT] = {
    [BOOLEAN] = "boolean",
    [CHAR] = "char",
    [INT] = "int",
    [FLOAT] = "float",
    [DOUBLE] = "double",
    [STRING] = "string",
    [ARRAY] = "array",
    [VOID] = "void",
    [NULO] = "null"
};

Result nuevoValorResultado(void* valor, TipoDato tipo) {
    Result resultado;
    resultado.tipo = tipo;
    resultado.valor = valor;
    resultado.linea = 0;
    resultado.columna = 0;
    resultado.isReturn = false;
    resultado.isError = false;
    resultado.isBreak = false;
    resultado.isContinue = false;
    resultado.esArray = false;
    resultado.tipoElemento = NULO;
    resultado.length = 0;
    resultado.numDims = 0;
    resultado.shape = NULL;
    return resultado;
}

Result nuevoValorResultadoVacio() {
    Result resultado;
    resultado.tipo = NULO;
    resultado.valor = NULL;
    resultado.linea = 0;
    resultado.columna = 0;
    resultado.isReturn = false;
    resultado.isError = false;
    resultado.isBreak = false;
    resultado.isContinue = false;
    resultado.esArray = false;
    resultado.tipoElemento = NULO;
    resultado.length = 0;
    resultado.numDims = 0;
    resultado.shape = NULL;
    return resultado;
}

TipoDato tipoResultante(Result valor1, Result valor2) {
    if (valor1.tipo >= valor2.tipo) {
        return valor1.tipo;
    } else {
        return valor2.tipo;
    }
}

static Result make_boxed_double(double v){ double* p=malloc(sizeof(double)); *p=v; return nuevoValorResultado(p, DOUBLE);} 
static Result make_boxed_float(float v){ float* p=malloc(sizeof(float)); *p=v; return nuevoValorResultado(p, FLOAT);} 
static Result make_boxed_int(int v){ int* p=malloc(sizeof(int)); *p=v; return nuevoValorResultado(p, INT);} 

static Result make_boxed_char(int v){ int* p=malloc(sizeof(int)); *p=v; return nuevoValorResultado(p, CHAR);} 

Result nuevoErrorResultado() {
    Result r;
    r.tipo = NULO;
    r.valor = NULL;
    r.linea = 0;
    r.columna = 0;
    r.isReturn = false;
    r.isError = true;
    r.isBreak = false;
    r.isContinue = false;
    r.esArray = false;
    r.tipoElemento = NULO;
    r.length = 0;
    r.numDims = 0;
    r.shape = NULL;
    return r;
}

Result convertirResultado(Result r, TipoDato destino, bool permitirNarrowing) {
    if (r.tipo == destino) return r;
    if (r.esArray || destino == ARRAY) {
        printf("Conversion no soportada con arrays\n");
        return r;
    }

    if (r.tipo == STRING || r.tipo == NULO || destino == STRING || destino == NULO) {
        printf("Conversion no soportada entre %s y %s\n", labelTipoDato[r.tipo], labelTipoDato[destino]);
        return r;
    }

    if (r.tipo == CHAR && destino == INT) return make_boxed_int(*(int*)r.valor);
    if (r.tipo == CHAR && destino == FLOAT) return make_boxed_float((float)*(int*)r.valor);
    if (r.tipo == CHAR && destino == DOUBLE) return make_boxed_double((double)*(int*)r.valor);
    if (r.tipo == INT && destino == FLOAT) return make_boxed_float((float)*(int*)r.valor);
    if (r.tipo == INT && destino == DOUBLE) return make_boxed_double((double)*(int*)r.valor);
    if (r.tipo == FLOAT && destino == DOUBLE) return make_boxed_double((double)*(float*)r.valor);


    if (permitirNarrowing) {
        if (r.tipo == DOUBLE && destino == FLOAT) return make_boxed_float((float)*(double*)r.valor);
        if (r.tipo == DOUBLE && destino == INT) return make_boxed_int((int)*(double*)r.valor);
    if (r.tipo == DOUBLE && destino == CHAR) return make_boxed_char((int)*(double*)r.valor);
        if (r.tipo == FLOAT && destino == INT) return make_boxed_int((int)*(float*)r.valor);
    if (r.tipo == FLOAT && destino == CHAR) return make_boxed_char((int)*(float*)r.valor);
    if (r.tipo == INT && destino == CHAR) return make_boxed_char((int)*(int*)r.valor);
    }
    printf("Conversion no permitida de %s a %s\n", labelTipoDato[r.tipo], labelTipoDato[destino]);
    return r;
}

Result defaultResultForType(TipoDato t) {
    switch(t) {
        case INT: return nuevoValorResultado(memcpy(malloc(sizeof(int)), (int[]){0}, sizeof(int)), INT);
        case FLOAT: return nuevoValorResultado(memcpy(malloc(sizeof(float)), (float[]){0.0f}, sizeof(float)), FLOAT);
        case DOUBLE: return nuevoValorResultado(memcpy(malloc(sizeof(double)), (double[]){0.0}, sizeof(double)), DOUBLE);
        case BOOLEAN: return nuevoValorResultado(memcpy(malloc(sizeof(bool)), (bool[]){false}, sizeof(bool)), BOOLEAN);
    case CHAR: return nuevoValorResultado(memcpy(malloc(sizeof(int)), (int[]){0}, sizeof(int)), CHAR);
    case STRING: return nuevoValorResultado(strdup(""), STRING);
    case VOID: return nuevoValorResultado(NULL, VOID);
        default: return nuevoValorResultado(NULL, NULO);
    }
}

Result crearArrayResult(TipoDato tipoElem, int length) {
    Result r = nuevoValorResultado(NULL, ARRAY);
    r.esArray = true;
    r.tipoElemento = tipoElem;
    r.length = length;
    r.numDims = 1;
    if (length >= 0) {
        r.shape = (int*)malloc(sizeof(int));
        if (r.shape) r.shape[0] = length; 
    }
    if (length > 0) {
        Result* items = (Result*)malloc(sizeof(Result) * (size_t)length);
        if (items) {
            for (int i = 0; i < length; ++i) {
                items[i] = defaultResultForType(tipoElem);
            }
        }
        r.valor = items; 
    }
    return r;
}

Result crearMatrizResult(TipoDato tipoElem, int filas, int cols) {
    if (filas < 0 || cols < 0) {
        return nuevoErrorResultado();
    }
    long total = (long)filas * (long)cols;
    if (total > 0x7FFFFFFF) { 
        return nuevoErrorResultado();
    }
    Result r = nuevoValorResultado(NULL, ARRAY);
    r.esArray = true;
    r.tipoElemento = tipoElem;
    r.numDims = 2;
    r.shape = (int*)malloc(sizeof(int) * 2);
    if (r.shape) { r.shape[0] = filas; r.shape[1] = cols; }
    r.length = (int)total;
    if (r.length > 0) {
        Result* items = (Result*)malloc(sizeof(Result) * (size_t)r.length);
        if (items) {
            for (int i = 0; i < r.length; ++i) {
                items[i] = defaultResultForType(tipoElem);
            }
        }
        r.valor = items;
    }
    return r;
}

Result crearMultiArrayResult(TipoDato tipoElem, int numDims, const int* dims){
    if(numDims <= 0 || !dims) return nuevoErrorResultado();
    if(numDims == 1) return crearArrayResult(tipoElem, dims[0]);
    if(numDims == 2) return crearMatrizResult(tipoElem, dims[0], dims[1]);
    long total = 1;
    for(int i=0;i<numDims;i++){
        if(dims[i] < 0){ return nuevoErrorResultado(); }
        total *= dims[i];
        if(total > 0x7FFFFFFF) return nuevoErrorResultado();
    }
    Result r = nuevoValorResultado(NULL, ARRAY);
    r.esArray = true;
    r.tipoElemento = tipoElem;
    r.numDims = numDims;
    r.shape = (int*)malloc(sizeof(int)* (size_t)numDims);
    if(!r.shape){ return nuevoErrorResultado(); }
    for(int i=0;i<numDims;i++) r.shape[i]=dims[i];
    r.length = (int)total;
    if(r.length>0){
        Result* items = (Result*)malloc(sizeof(Result)*(size_t)r.length);
        if(!items){ free(r.shape); return nuevoErrorResultado(); }
        for(int i=0;i<r.length;i++) items[i]= defaultResultForType(tipoElem);
        r.valor = items;
    }
    return r;
}

void freeArrayResult(Result* r){
    if(!r) return;
    if(!r->esArray || r->tipo != ARRAY) return;

    if(r->valor && r->length > 0){
        Result* items = (Result*)r->valor;
        for(int i=0;i<r->length;i++){
            if(items[i].tipo == STRING && items[i].valor){
                free(items[i].valor);
            } else if(items[i].tipo == ARRAY && items[i].esArray){
                freeArrayResult(&items[i]);
            }
        }
        free(items);
    }
    if(r->shape) free(r->shape);
    r->valor = NULL; r->shape=NULL; r->length=0; r->numDims=0; r->esArray=false; r->tipoElemento=NULO;
}