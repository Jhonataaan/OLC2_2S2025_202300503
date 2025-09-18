#include "matrix_access.h"
#include "context/context.h"
#include "context/errores.h"
#include "context/result.h"
#include "context/tablaSimbolos.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "parser.tab.h"

typedef struct {
    AbstractExpresion base;
    char* id;
    AbstractExpresion* filaExpr;
    AbstractExpresion* colExpr;
} MatrixAccessExpresion;

static Result interpretMatrixAccess(AbstractExpresion* self, Context* ctx){
    MatrixAccessExpresion* n = (MatrixAccessExpresion*)self;
    Symbol* sym = buscarTablaSimbolos(ctx, n->id);
    if(!sym){
        char msg[128]; snprintf(msg,sizeof(msg), "Identificador no declarado '%s'", n->id);
        registrarError("Semántico", msg, ctx&&ctx->ambito?ctx->ambito:"Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    if(sym->tipo != ARRAY){
        char msg[128]; snprintf(msg,sizeof(msg), "'%s' no es un array/matriz", n->id);
        registrarError("Semántico", msg, ctx&&ctx->ambito?ctx->ambito:"Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    Result* mat = (Result*)sym->valor;
    if(!mat || !mat->esArray || mat->numDims != 2){
        registrarError("Semántico", "Acceso no 2D sobre símbolo", ctx&&ctx->ambito?ctx->ambito:"Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    Result rf = n->filaExpr->interpret(n->filaExpr, ctx);
    if(rf.isError) return rf;
    Result rc = n->colExpr->interpret(n->colExpr, ctx);
    if(rc.isError) return rc;
    if(rf.tipo != INT || rc.tipo != INT){
        registrarError("Semántico", "Índices de matriz no enteros", ctx&&ctx->ambito?ctx->ambito:"Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    int f = *(int*)rf.valor;
    int c = *(int*)rc.valor;
    int filas = mat->shape? mat->shape[0] : 0;
    int cols = mat->shape? mat->shape[1] : 0;
    if(f < 0 || f >= filas || c < 0 || c >= cols){
        registrarError("Semántico", "Índice de matriz fuera de rango", ctx&&ctx->ambito?ctx->ambito:"Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    int idx = f * cols + c;
    Result* items = (Result*)mat->valor;
    return items[idx];
}

AbstractExpresion* nuevoMatrixAccessExpresion(char* id, AbstractExpresion* filaExpr, AbstractExpresion* colExpr){
    MatrixAccessExpresion* n = (MatrixAccessExpresion*)malloc(sizeof(MatrixAccessExpresion));
    if(!n) return NULL;
    memset(n,0,sizeof(*n));
    buildAbstractExpresion(&n->base, interpretMatrixAccess);
    setTag((AbstractExpresion*)n, "Acceso matriz");
#ifdef YYLTYPE_IS_TRIVIAL
    extern struct YYLTYPE yylloc;
    n->base.linea = yylloc.first_line;
    n->base.columna = yylloc.first_column;
#endif
    n->id = id;
    n->filaExpr = filaExpr;
    n->colExpr = colExpr;
    if(filaExpr) agregarHijo((AbstractExpresion*)n, filaExpr);
    if(colExpr) agregarHijo((AbstractExpresion*)n, colExpr);
    return (AbstractExpresion*)n;
}
