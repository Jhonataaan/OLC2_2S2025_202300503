#include "matrix_new.h"
#include "context/errores.h"
#include "context/context.h"
#include "context/tablaSimbolos.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "parser.tab.h"

AbstractExpresion* nuevoMatrixNewDeclaracion(TipoDato baseTipo, char* id, TipoDato newTipo, AbstractExpresion* filasExpr, AbstractExpresion* colsExpr) {
    MatrixNewDeclaracion* n = (MatrixNewDeclaracion*)malloc(sizeof(MatrixNewDeclaracion));
    if(!n) return NULL;
    memset(n,0,sizeof(*n));
    buildAbstractExpresion(&n->base, interpretMatrixNewDeclaracion);
    setTag((AbstractExpresion*)n, "Declaracion matriz");
#ifdef YYLTYPE_IS_TRIVIAL
    extern struct YYLTYPE yylloc;
    n->base.linea = yylloc.first_line;
    n->base.columna = yylloc.first_column;
#endif
    n->baseTipo = baseTipo;
    n->id = id;
    n->newTipo = newTipo;
    n->filasExpr = filasExpr;
    n->colsExpr = colsExpr;
    if(filasExpr) agregarHijo((AbstractExpresion*)n, filasExpr);
    if(colsExpr) agregarHijo((AbstractExpresion*)n, colsExpr);
    return (AbstractExpresion*)n;
}

static int evalDim(AbstractExpresion* e, Context* ctx, int* ok){
    if(!e){ *ok = 0; return 0; }
    Result r = e->interpret(e, ctx);
    if(r.isError){ *ok = 0; return 0; }
    if(r.tipo != INT){ *ok = 0; return 0; }
    int v = *(int*)r.valor;
    *ok = (v >= 0);
    return v;
}

Result interpretMatrixNewDeclaracion(AbstractExpresion* self, Context* ctx){
    MatrixNewDeclaracion* n = (MatrixNewDeclaracion*)self;
    if(n->baseTipo != n->newTipo){
        registrarError("Semántico", "Tipo base y tipo de new no coinciden en declaración de matriz", ctx&&ctx->ambito?ctx->ambito:"Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    int ok1=1, ok2=1;
    int filas = evalDim(n->filasExpr, ctx, &ok1);
    int cols = evalDim(n->colsExpr, ctx, &ok2);
    if(!ok1 || !ok2){
        registrarError("Semántico", "Dimensiones de matriz inválidas", ctx&&ctx->ambito?ctx->ambito:"Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    Result mat = crearMatrizResult(n->baseTipo, filas, cols);
    if(mat.isError){
        registrarError("Semántico", "No se pudo crear matriz", ctx&&ctx->ambito?ctx->ambito:"Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    Result* heapRes = (Result*)malloc(sizeof(Result));
    if(!heapRes){
        registrarError("Semántico", "Memoria insuficiente para matriz", ctx&&ctx->ambito?ctx->ambito:"Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    *heapRes = mat;
    Symbol* s = nuevoVariable(n->id, heapRes, ARRAY);
    agregarSymbol(ctx, s);
    if(ctx && ctx->ultimoSymbol != s){
        free(heapRes);
        registrarError("Semántico", "Símbolo duplicado en declaración de matriz", ctx->ambito?ctx->ambito:"Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    if(ctx && ctx->ultimoSymbol == s){
        registrarSimbolo(n->id, VARIABLE, ARRAY, 2, ctx->ambito?ctx->ambito:"Global", self->linea, self->columna);
        actualizarSimboloArray(n->id, mat.tipoElemento, mat.shape, mat.numDims);
    }
    return nuevoValorResultadoVacio();
}

void freeMatrixNewDeclaracion(AbstractExpresion* self){
    MatrixNewDeclaracion* n = (MatrixNewDeclaracion*)self;
    if(n->id) free(n->id);
    free(n);
}
