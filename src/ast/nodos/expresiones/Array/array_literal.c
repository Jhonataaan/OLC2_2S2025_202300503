#include "array_literal.h"
#include "context/context.h"
#include "context/errores.h"
#include "context/result.h"
#include <stdlib.h>
#include <string.h>
#include "parser.tab.h"

AbstractExpresion* nuevoArrayLiteralExpresion(AbstractExpresion* listaElementos) {
    ArrayLiteralExpresion* n = (ArrayLiteralExpresion*)malloc(sizeof(ArrayLiteralExpresion));
    if (!n) return NULL;
    memset(n,0,sizeof(*n));
    buildAbstractExpresion(&n->base, interpretArrayLiteralExpresion);
    setTag((AbstractExpresion*)n, "ArrayLiteral");
    extern struct YYLTYPE yylloc;
    n->base.linea = yylloc.first_line;
    n->base.columna = yylloc.first_column;
    n->elementos = listaElementos;
    if (listaElementos) agregarHijo((AbstractExpresion*)n, listaElementos);
    return (AbstractExpresion*)n;
}

AbstractExpresion* nuevoArrayLiteralVacioExpresion(void){
    ArrayLiteralExpresion* n = (ArrayLiteralExpresion*)malloc(sizeof(ArrayLiteralExpresion));
    if(!n) return NULL; memset(n,0,sizeof(*n));
    buildAbstractExpresion(&n->base, interpretArrayLiteralExpresion);
    setTag((AbstractExpresion*)n, "ArrayLiteral");
    extern struct YYLTYPE yylloc;
    n->base.linea = yylloc.first_line;
    n->base.columna = yylloc.first_column;
    n->elementos = NULL; /* sin hijos */
    return (AbstractExpresion*)n;
}

Result interpretArrayLiteralExpresion(AbstractExpresion* self, Context* ctx) {
    ArrayLiteralExpresion* n = (ArrayLiteralExpresion*)self;
    if (!n->elementos) {
        /* array vacio*/
        Result r = crearArrayResult(NULO, 0);
        r.tipoElemento = NULO; /* asegurar */
        return r;
    }
    AbstractExpresion* lista = n->elementos; 
    int len = (int)lista->numHijos;
    if (len == 0) {
        Result r = crearArrayResult(NULO, 0);
        r.tipoElemento = NULO;
        return r;
    }

    Result* evaluados = (Result*)malloc(sizeof(Result)*(size_t)len);
    if(!evaluados) return nuevoErrorResultado();
    bool anyError = false;
    for(int i=0;i<len;++i){
        evaluados[i] = lista->hijos[i]->interpret(lista->hijos[i], ctx);
        if(evaluados[i].isError){ anyError = true; break; }
    }
    if(anyError){
        free(evaluados);
        return nuevoErrorResultado();
    }
    bool todosArrays = true;
    if(len>0){
        for(int i=0;i<len;++i){
            if(!(evaluados[i].tipo==ARRAY && evaluados[i].esArray)) { todosArrays=false; break; }
        }
    }
    if(todosArrays){
        int childDims = evaluados[0].numDims;
        TipoDato tipoElem = evaluados[0].tipoElemento;
        int* childShape = evaluados[0].shape;
        int childLength = evaluados[0].length;
        for(int i=1;i<len;++i){
            if(evaluados[i].numDims != childDims || evaluados[i].tipoElemento != tipoElem){
                registrarError("Semántico", "Dimensiones o tipo inconsistente en literal de array N-D", ctx && ctx->ambito? ctx->ambito: "Global", lista->hijos[i]->linea, lista->hijos[i]->columna);
                free(evaluados); return nuevoErrorResultado();
            }
            for(int d=0; d<childDims; ++d){
                if(!evaluados[i].shape || evaluados[i].shape[d] != childShape[d]){
                    registrarError("Semántico", "Forma inconsistente en literal de array N-D", ctx && ctx->ambito? ctx->ambito: "Global", lista->hijos[i]->linea, lista->hijos[i]->columna);
                    free(evaluados); return nuevoErrorResultado();
                }
            }
        }

        int newDims = childDims + 1;
        int* dims = (int*)malloc(sizeof(int)*(size_t)newDims);
        if(!dims){ free(evaluados); return nuevoErrorResultado(); }
        dims[0] = len;
        for(int d=0; d<childDims; ++d) dims[d+1] = childShape[d];
        Result multi = crearMultiArrayResult(tipoElem, newDims, dims);
        free(dims);
        if(multi.isError){ free(evaluados); return multi; }

        Result* plano = (Result*)multi.valor;
        for(int i=0;i<len;++i){
            Result hijo = evaluados[i];
            Result* hijoItems = (Result*)hijo.valor;
            /* hijo.length == childLength */
            memcpy(&plano[i*childLength], hijoItems, sizeof(Result)*(size_t)childLength);
        }
        free(evaluados);
        return multi;
    }

    for(int i=0;i<len;++i){
        if(evaluados[i].tipo==ARRAY){
            registrarError("Semántico", "Literal de array mezcla arrays y escalares (no soportado)", ctx && ctx->ambito? ctx->ambito: "Global", lista->hijos[i]->linea, lista->hijos[i]->columna);
            free(evaluados); return nuevoErrorResultado();
        }
    }

    TipoDato base = evaluados[0].tipo;
    Result arr = crearArrayResult(base, len);
    if(!arr.valor){ free(evaluados); return arr; }
    Result* items = (Result*)arr.valor;
    items[0] = evaluados[0];
    for(int i=1;i<len;++i){
        Result ri = evaluados[i];
        if(ri.tipo != base){
            Result conv = convertirResultado(ri, base, false);
            if(conv.tipo != base){
                registrarError("Semántico", "Tipos incompatibles en literal de array", ctx && ctx->ambito? ctx->ambito: "Global", lista->hijos[i]->linea, lista->hijos[i]->columna);
                free(evaluados);
                return nuevoErrorResultado();
            }
            ri = conv;
        }
        items[i] = ri;
    }
    free(evaluados);
    return arr;
}