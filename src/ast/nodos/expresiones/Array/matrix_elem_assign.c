#include "context/context.h"
#include "context/errores.h"
#include "context/result.h"
#include "context/tablaSimbolos.h"
#include "ast/AbstractExpresion.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "parser.tab.h"

typedef struct {
    AbstractExpresion base;
    char* id;
    AbstractExpresion* filaExpr;
    AbstractExpresion* colExpr;
    AbstractExpresion* valueExpr;
} MatrixElemAssignExpresion;

static Result interpretMatrixElemAssign(AbstractExpresion* self, Context* ctx){
    MatrixElemAssignExpresion* n = (MatrixElemAssignExpresion*)self;
    Symbol* sym = buscarTablaSimbolos(ctx, n->id);
    if(!sym){
        char msg[128]; snprintf(msg,sizeof(msg), "Asignación a matriz no declarada '%s'", n->id);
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
        registrarError("Semántico", "Asignación 2D sobre símbolo no matriz", ctx&&ctx->ambito?ctx->ambito:"Global", self->linea, self->columna);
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
    int f = *(int*)rf.valor; int c = *(int*)rc.valor;
    int filas = mat->shape? mat->shape[0] : 0; int cols = mat->shape? mat->shape[1] : 0;
    if(f < 0 || f >= filas || c < 0 || c >= cols){
        registrarError("Semántico", "Índice de matriz fuera de rango", ctx&&ctx->ambito?ctx->ambito:"Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    Result valor = n->valueExpr->interpret(n->valueExpr, ctx);
    if(valor.isError) return valor;
    if(valor.tipo != mat->tipoElemento){
        Result conv = convertirResultado(valor, mat->tipoElemento, false);
        if(conv.tipo != mat->tipoElemento){
            registrarError("Semántico", "Tipo incompatible en asignación de matriz", ctx&&ctx->ambito?ctx->ambito:"Global", self->linea, self->columna);
            return nuevoErrorResultado();
        }
        valor = conv;
    }
    int idx = f * cols + c;
    Result* items = (Result*)mat->valor;
    Result old = items[idx];
    if(old.tipo == STRING && old.valor) free(old.valor);
    items[idx] = valor;
    return nuevoValorResultadoVacio();
}

AbstractExpresion* nuevoMatrixElemAsignacion(char* id, AbstractExpresion* filaExpr, AbstractExpresion* colExpr, AbstractExpresion* valueExpr){
    MatrixElemAssignExpresion* n = (MatrixElemAssignExpresion*)malloc(sizeof(MatrixElemAssignExpresion));
    if(!n) return NULL;
    memset(n,0,sizeof(*n));
    buildAbstractExpresion(&n->base, interpretMatrixElemAssign);
    setTag((AbstractExpresion*)n, "Asignacion elemento matriz");
#ifdef YYLTYPE_IS_TRIVIAL
    extern struct YYLTYPE yylloc;
    n->base.linea = yylloc.first_line;
    n->base.columna = yylloc.first_column;
#endif
    n->id = id; n->filaExpr = filaExpr; n->colExpr = colExpr; n->valueExpr = valueExpr;
    if(filaExpr) agregarHijo((AbstractExpresion*)n, filaExpr);
    if(colExpr) agregarHijo((AbstractExpresion*)n, colExpr);
    if(valueExpr) agregarHijo((AbstractExpresion*)n, valueExpr);
    return (AbstractExpresion*)n;
}
