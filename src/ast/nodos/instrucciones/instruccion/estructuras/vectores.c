#include "ast/nodos/instrucciones/instruccion/estructuras/array_new.h"
#include "../../../../../context/errores.h"
#include "../../../../../context/context.h"
#include "../../../../../context/tablaSimbolos.h"
#include "parser.tab.h" /* yylloc */
#include <stdlib.h>
#include <string.h>

AbstractExpresion* nuevoArrayNewDeclaracion(TipoDato baseTipo, char* id, TipoDato newTipo, AbstractExpresion* sizeExpr){
    ArrayNewDeclaracion* n = (ArrayNewDeclaracion*)malloc(sizeof(ArrayNewDeclaracion));
    if(!n) return NULL;
    memset(n,0,sizeof(ArrayNewDeclaracion));
    buildAbstractExpresion(&n->base, interpretArrayNewDeclaracion);
    setTag((AbstractExpresion*)n, "Declaracion vector");
    extern struct YYLTYPE yylloc;
    n->base.linea = yylloc.first_line;
    n->base.columna = yylloc.first_column;
    n->baseTipo = baseTipo;
    n->id = id;
    n->newTipo = newTipo;
    n->sizeExpr = sizeExpr;
    if(sizeExpr) agregarHijo((AbstractExpresion*)n, sizeExpr);
    return (AbstractExpresion*)n;
}

static bool tiposIguales(TipoDato a, TipoDato b){
    return a == b;
}

Result interpretArrayNewDeclaracion(AbstractExpresion* self, Context* ctx){
    ArrayNewDeclaracion* n = (ArrayNewDeclaracion*)self;
    Result res = nuevoValorResultadoVacio();
    if(!tiposIguales(n->baseTipo, n->newTipo)){
        registrarError("Semántico", "Tipo base y tipo de new no coinciden en declaración de array",
                       ctx && ctx->ambito ? ctx->ambito : "Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    if(!n->sizeExpr){
        registrarError("Semántico", "Declaración de array sin tamaño", ctx && ctx->ambito ? ctx->ambito : "Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    Result tam = n->sizeExpr->interpret(n->sizeExpr, ctx);
    if(tam.isError) return tam;
    if(tam.tipo != INT){
        registrarError("Semántico", "Tamaño de array no entero", ctx && ctx->ambito ? ctx->ambito : "Global", n->sizeExpr->linea, n->sizeExpr->columna);
        return nuevoErrorResultado();
    }
    int len = *(int*)tam.valor;
    if(len < 0){
        registrarError("Semántico", "Tamaño de array negativo", ctx && ctx->ambito ? ctx->ambito : "Global", n->sizeExpr->linea, n->sizeExpr->columna);
        return nuevoErrorResultado();
    }
    Result arrayRes = crearArrayResult(n->baseTipo, len);

    Result* heapRes = (Result*)malloc(sizeof(Result));
    if(!heapRes) {
        registrarError("Semántico", "Memoria insuficiente para array", ctx && ctx->ambito ? ctx->ambito : "Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    *heapRes = arrayRes;
    Symbol* s = nuevoVariable(n->id, heapRes, ARRAY);
    agregarSymbol(ctx, s);
    if (ctx && ctx->ultimoSymbol != s) {
        registrarError("Semántico", "Símbolo duplicado en declaración de array", ctx->ambito ? ctx->ambito : "Global", self->linea, self->columna);
        free(heapRes);
    } else if (ctx && ctx->ultimoSymbol == s) {
        registrarSimbolo(n->id, VARIABLE, ARRAY, 1, ctx->ambito ? ctx->ambito : "Global", self->linea, self->columna);
        actualizarSimboloArray(n->id, arrayRes.tipoElemento, arrayRes.shape, arrayRes.numDims);
    }
    return res;
}

void freeArrayNewDeclaracion(AbstractExpresion* self){
    ArrayNewDeclaracion* n = (ArrayNewDeclaracion*)self;
    if(n->id) free(n->id);

    free(n);
}