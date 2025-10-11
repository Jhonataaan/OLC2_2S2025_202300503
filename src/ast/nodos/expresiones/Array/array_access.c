#include "array_access.h"
#include "context/context.h"
#include "context/errores.h"
#include <stdlib.h>
#include <string.h>
#include "parser.tab.h"

AbstractExpresion* nuevoArrayAccessExpresion(char* id, AbstractExpresion* indexExpr) {
    ArrayAccessExpresion* n = (ArrayAccessExpresion*)malloc(sizeof(ArrayAccessExpresion));
    if (!n) return NULL;
    memset(n, 0, sizeof(ArrayAccessExpresion));
    buildAbstractExpresion(&n->base, interpretArrayAccessExpresion);
    setTag((AbstractExpresion*)n, "Acceso vector");
    extern struct YYLTYPE yylloc;
    n->base.linea = yylloc.first_line;
    n->base.columna = yylloc.first_column;
    n->id = id;
    n->indexExpr = indexExpr;
    if (indexExpr) agregarHijo((AbstractExpresion*)n, indexExpr);
    return (AbstractExpresion*)n;
}

Result interpretArrayAccessExpresion(AbstractExpresion* self, Context* ctx) {
    ArrayAccessExpresion* n = (ArrayAccessExpresion*)self;
    if (!n->id) return nuevoErrorResultado();
    Symbol* sym = buscarTablaSimbolos(ctx, n->id);
    if (!sym) {
        char msg[128]; snprintf(msg, sizeof(msg), "Identificador no declarado '%s'", n->id);
        registrarError("Semántico", msg, ctx && ctx->ambito? ctx->ambito: "Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    if (sym->tipo != ARRAY) {
        char msg[128]; snprintf(msg, sizeof(msg), "'%s' no es un array", n->id);
        registrarError("Semántico", msg, ctx && ctx->ambito? ctx->ambito: "Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    if (!n->indexExpr) {
        registrarError("Semántico", "Acceso a array sin índice", ctx && ctx->ambito? ctx->ambito: "Global", self->linea, self->columna);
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
    if(idx < 0) {
        idx = arrRes->length + idx;
    }
    if (idx < 0 || idx >= arrRes->length) {
        registrarError("Semántico", "Índice fuera de rango", ctx && ctx->ambito? ctx->ambito: "Global", n->indexExpr->linea, n->indexExpr->columna);
        return nuevoErrorResultado();
    }
    Result* items = (Result*)arrRes->valor;
    Result elemento = items[idx];
    return elemento;
}