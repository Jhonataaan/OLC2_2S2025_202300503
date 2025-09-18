// Asignación a elemento de array: id[expr] = valor
#include "context/context.h"
#include "context/errores.h"
#include "context/result.h"
#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include <stdlib.h>
#include <string.h>

typedef struct ArrayElemAssignExpresion {
    AbstractExpresion base;
    char* id;
    AbstractExpresion* indexExpr;
    AbstractExpresion* valueExpr;
} ArrayElemAssignExpresion;

static Result interpretArrayElemAssign(AbstractExpresion* self, Context* ctx) {
    ArrayElemAssignExpresion* n = (ArrayElemAssignExpresion*)self;
    Symbol* sym = buscarTablaSimbolos(ctx, n->id);
    if (!sym) {
        char msg[128]; snprintf(msg, sizeof(msg), "Asignación a array no declarado '%s'", n->id);
        registrarError("Semántico", msg, ctx && ctx->ambito? ctx->ambito: "Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    if (sym->tipo != ARRAY) {
        char msg[128]; snprintf(msg, sizeof(msg), "'%s' no es un array", n->id);
        registrarError("Semántico", msg, ctx && ctx->ambito? ctx->ambito: "Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    Result idxR = n->indexExpr->interpret(n->indexExpr, ctx);
    if (idxR.isError) return idxR;
    if (idxR.tipo != INT) {
        registrarError("Semántico", "Índice de array no entero", ctx && ctx->ambito? ctx->ambito: "Global", n->indexExpr->linea, n->indexExpr->columna);
        return nuevoErrorResultado();
    }
    int idx = *(int*)idxR.valor;
    Result* arrRes = (Result*)sym->valor;
    if (!arrRes || !arrRes->esArray) {
        registrarError("Semántico", "Símbolo no contiene array válido", ctx && ctx->ambito? ctx->ambito: "Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    if (idx < 0 || idx >= arrRes->length) {
        registrarError("Semántico", "Índice fuera de rango", ctx && ctx->ambito? ctx->ambito: "Global", n->indexExpr->linea, n->indexExpr->columna);
        return nuevoErrorResultado();
    }
    Result valueR = n->valueExpr->interpret(n->valueExpr, ctx);
    if (valueR.isError) return valueR;

    if (valueR.tipo != arrRes->tipoElemento && !(valueR.tipo == NULO && arrRes->tipoElemento == STRING)) {
        Result conv = convertirResultado(valueR, arrRes->tipoElemento, false);
        if (conv.tipo != arrRes->tipoElemento) {
            char msg[128]; snprintf(msg, sizeof(msg), "Tipo incompatible en asignación a %s[%d]", n->id, idx);
            registrarError("Semántico", msg, ctx && ctx->ambito? ctx->ambito: "Global", self->linea, self->columna);
            return nuevoErrorResultado();
        }
        valueR = conv;
    }
    Result* items = (Result*)arrRes->valor;
    Result old = items[idx];
    if (old.tipo == STRING && old.valor) free(old.valor);
    items[idx] = valueR;
    return nuevoValorResultadoVacio();
}

AbstractExpresion* nuevoArrayElemAsignacion(char* id, AbstractExpresion* indexExpr, AbstractExpresion* valueExpr) {
    ArrayElemAssignExpresion* n = (ArrayElemAssignExpresion*)malloc(sizeof(ArrayElemAssignExpresion));
    if (!n) return NULL;
    memset(n,0,sizeof(*n));
    buildAbstractExpresion(&n->base, interpretArrayElemAssign);
    setTag((AbstractExpresion*)n, "Asignacion array");
    #ifdef YYLTYPE_IS_TRIVIAL
    extern struct YYLTYPE yylloc;
    n->base.linea = yylloc.first_line;
    n->base.columna = yylloc.first_column;
    #endif
    n->id = id;
    n->indexExpr = indexExpr;
    n->valueExpr = valueExpr;
    if (indexExpr) agregarHijo((AbstractExpresion*)n, indexExpr);
    if (valueExpr) agregarHijo((AbstractExpresion*)n, valueExpr);
    return (AbstractExpresion*)n;
}