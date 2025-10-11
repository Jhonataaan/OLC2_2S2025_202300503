#include "context/context.h"
#include "context/result.h"
#include "context/errores.h"
#include "context/tablaSimbolos.h"
#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "parser.tab.h"

typedef struct {
    AbstractExpresion base;
    char* id;
    AbstractExpresion* indices;
} MultiArrayAccess;

typedef struct {
    AbstractExpresion base;
    char* id;
    AbstractExpresion* indices;
    AbstractExpresion* valueExpr;
} MultiArrayElemAssign;

typedef struct {
    AbstractExpresion base;
    TipoDato baseTipo;
    char* id;
    TipoDato newTipo;
    AbstractExpresion* dims; 
} MultiArrayNewDecl;

typedef struct {
    AbstractExpresion base;
    TipoDato baseTipo; 
    AbstractExpresion* dims;
} MultiArrayNewExpr;

typedef struct {
    AbstractExpresion base;
    TipoDato baseTipo;
    char* id;
    int numDims;
} MultiArrayDeclSinInit;

static int collectInts(AbstractExpresion* list, Context* ctx, int** outDims){
    if(!list) return 0;
    int n = list->numHijos;
    if(n <=0){ *outDims=NULL; return 0; }
    int* dims = (int*)malloc(sizeof(int)* (size_t)n);
    if(!dims) return -1;
    for(int i=0;i<n;i++){
        AbstractExpresion* e = list->hijos[i];
        Result r = e->interpret(e, ctx);
        if(r.isError || r.tipo!=INT){
            free(dims); return -1;
        }
        int v = *(int*)r.valor;
        if(v < 0){ free(dims); return -1; }
        dims[i]=v;
    }
    *outDims = dims;
    return n;
}

static Result interpretMultiAccess(AbstractExpresion* self, Context* ctx){
    MultiArrayAccess* n = (MultiArrayAccess*)self;
    Symbol* sym = buscarTablaSimbolos(ctx, n->id);
    if(!sym){
        char msg[128]; snprintf(msg,sizeof(msg), "Identificador no declarado '%s'", n->id);
        registrarError("Semántico", msg, ctx&&ctx->ambito?ctx->ambito:"Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    if(sym->tipo != ARRAY){
        registrarError("Semántico", "Acceso N-D a símbolo no array", ctx&&ctx->ambito?ctx->ambito:"Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    Result* arr = (Result*)sym->valor;
    if(!arr || !arr->esArray){
        registrarError("Semántico", "Símbolo no contiene array válido", ctx&&ctx->ambito?ctx->ambito:"Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    int requested = n->indices? n->indices->numHijos : 0;
    if(requested <= 0 || requested > arr->numDims){
        registrarError("Semántico", "Número de índices no coincide con dimensiones", ctx&&ctx->ambito?ctx->ambito:"Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    long offset = 0;

    for (int d = 0; d < requested; ++d) {
        AbstractExpresion* idxExpr = n->indices->hijos[d];
        Result ir = idxExpr->interpret(idxExpr, ctx);
        if (ir.isError || ir.tipo != INT) {
            registrarError("Semántico", "Índice no entero", ctx&&ctx->ambito?ctx->ambito:"Global", idxExpr->linea, idxExpr->columna);
            return nuevoErrorResultado();
        }
        int iv = *(int*)ir.valor;
        int dimSize = arr->shape ? arr->shape[d] : 0;
        if (iv < 0) iv = dimSize + iv;
        if (iv < 0 || iv >= dimSize) {
            registrarError("Semántico", "Índice fuera de rango", ctx&&ctx->ambito?ctx->ambito:"Global", idxExpr->linea, idxExpr->columna);
            return nuevoErrorResultado();
        }
        long stride = 1;
        for (int k = d + 1; k < arr->numDims; ++k) {
            stride *= (long)(arr->shape ? arr->shape[k] : 0);
        }
    offset += (long)iv * stride;
    }
    if(offset <0 || offset >= arr->length){
        registrarError("Semántico", "Offset fuera de rango", ctx&&ctx->ambito?ctx->ambito:"Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    Result* items = (Result*)arr->valor;

    if (requested == arr->numDims) {
        return items[offset];
    }

    int remDims = arr->numDims - requested;
    Result sub = nuevoValorResultado(NULL, ARRAY);
    sub.esArray = true;
    sub.tipoElemento = arr->tipoElemento;
    sub.numDims = remDims;
    sub.shape = (int*)malloc(sizeof(int) * (size_t)remDims);
    if (!sub.shape) return nuevoErrorResultado();
    long total = 1;
    for (int i = 0; i < remDims; ++i) {
        int dimSize = arr->shape[requested + i];
        sub.shape[i] = dimSize;
        total *= dimSize;
    }
    sub.length = (int)total;
     sub.valor = (void*)&items[offset];
    sub.linea = self->linea;
    sub.columna = self->columna;
    return sub;
}

AbstractExpresion* nuevoMultiArrayAccessExpresion(char* id, AbstractExpresion* indicesLista){
    MultiArrayAccess* n = (MultiArrayAccess*)malloc(sizeof(MultiArrayAccess));
    if(!n) return NULL; memset(n,0,sizeof(*n));
    buildAbstractExpresion(&n->base, interpretMultiAccess);
    setTag((AbstractExpresion*)n, "Acceso array");
    #ifdef YYLTYPE_IS_TRIVIAL
    extern struct YYLTYPE yylloc; n->base.linea= yylloc.first_line; n->base.columna= yylloc.first_column; 
    #endif
    n->id = id; n->indices = indicesLista;
    if(indicesLista) agregarHijo((AbstractExpresion*)n, indicesLista);
    return (AbstractExpresion*)n;
}

static Result interpretMultiElemAssign(AbstractExpresion* self, Context* ctx){
    MultiArrayElemAssign* n = (MultiArrayElemAssign*)self;
    Symbol* sym = buscarTablaSimbolos(ctx, n->id);
    if(!sym){ registrarError("Semántico", "Asignación N-D a id no declarado", ctx&&ctx->ambito?ctx->ambito:"Global", self->linea, self->columna); return nuevoErrorResultado(); }
    if(sym->tipo != ARRAY){ registrarError("Semántico", "Símbolo no es array", ctx&&ctx->ambito?ctx->ambito:"Global", self->linea, self->columna); return nuevoErrorResultado(); }
    Result* arr = (Result*)sym->valor;
    if(!arr || !arr->esArray){ registrarError("Semántico", "Símbolo sin array válido", ctx&&ctx->ambito?ctx->ambito:"Global", self->linea, self->columna); return nuevoErrorResultado(); }
    int requested = n->indices? n->indices->numHijos:0;
    if(requested != arr->numDims){ registrarError("Semántico", "Número de índices no coincide con dimensiones", ctx&&ctx->ambito?ctx->ambito:"Global", self->linea, self->columna); return nuevoErrorResultado(); }
    long offset=0; long stride=1;
    for(int d= arr->numDims-1; d>=0; --d){
        AbstractExpresion* idxExpr = n->indices->hijos[d];
        Result ir = idxExpr->interpret(idxExpr, ctx);
        if(ir.isError || ir.tipo!=INT){ registrarError("Semántico", "Índice no entero", ctx&&ctx->ambito?ctx->ambito:"Global", idxExpr->linea, idxExpr->columna); return nuevoErrorResultado(); }
        int iv = *(int*)ir.valor; int dimSize = arr->shape?arr->shape[d]:0;
            if(iv< 0) iv = dimSize + iv;
            if(iv<0 || iv>=dimSize){ registrarError("Semántico", "Índice fuera de rango", ctx&&ctx->ambito?ctx->ambito:"Global", idxExpr->linea, idxExpr->columna); return nuevoErrorResultado(); }
        offset += (long)iv * stride; stride *= dimSize;
    }
    if(offset<0 || offset>=arr->length){ registrarError("Semántico", "Offset fuera de rango", ctx&&ctx->ambito?ctx->ambito:"Global", self->linea, self->columna); return nuevoErrorResultado(); }
    Result val = n->valueExpr->interpret(n->valueExpr, ctx); if(val.isError) return val;
    if(val.tipo != arr->tipoElemento && !(val.tipo==NULO && arr->tipoElemento==STRING)){
        Result conv = convertirResultado(val, arr->tipoElemento, false);
        if(conv.tipo != arr->tipoElemento){ registrarError("Semántico", "Tipo incompatible en asignación N-D", ctx&&ctx->ambito?ctx->ambito:"Global", self->linea, self->columna); return nuevoErrorResultado(); }
        val = conv;
    }
    Result* items = (Result*)arr->valor;
    Result old = items[offset]; if(old.tipo==STRING && old.valor) free(old.valor);
    items[offset] = val;
    return nuevoValorResultadoVacio();
}

AbstractExpresion* nuevoMultiArrayElemAsignacion(char* id, AbstractExpresion* indicesLista, AbstractExpresion* valueExpr){
    MultiArrayElemAssign* n = (MultiArrayElemAssign*)malloc(sizeof(MultiArrayElemAssign));
    if(!n) return NULL; memset(n,0,sizeof(*n));
    buildAbstractExpresion(&n->base, interpretMultiElemAssign);
    setTag((AbstractExpresion*)n, "Asignacion array");
    #ifdef YYLTYPE_IS_TRIVIAL
    extern struct YYLTYPE yylloc; n->base.linea= yylloc.first_line; n->base.columna= yylloc.first_column; 
    #endif
    n->id=id; n->indices=indicesLista; n->valueExpr=valueExpr;
    if(indicesLista) agregarHijo((AbstractExpresion*)n, indicesLista);
    if(valueExpr) agregarHijo((AbstractExpresion*)n, valueExpr);
    return (AbstractExpresion*)n;
}

static Result interpretMultiArrayNewDecl(AbstractExpresion* self, Context* ctx){
    MultiArrayNewDecl* n = (MultiArrayNewDecl*)self;
    if(n->baseTipo != n->newTipo){
        registrarError("Semántico", "Tipo base y new no coinciden en new N-D", ctx&&ctx->ambito?ctx->ambito:"Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    int* dims=NULL; int nd = collectInts(n->dims, ctx, &dims);
    if(nd <=0){ registrarError("Semántico", "Dimensiones inválidas en new N-D", ctx&&ctx->ambito?ctx->ambito:"Global", self->linea, self->columna); return nuevoErrorResultado(); }
    Result arr = crearMultiArrayResult(n->baseTipo, nd, dims);
    if(arr.isError){ registrarError("Semántico", "No se pudo crear array N-D", ctx&&ctx->ambito?ctx->ambito:"Global", self->linea, self->columna); free(dims); return nuevoErrorResultado(); }
    free(dims);
    Result* heapRes = (Result*)malloc(sizeof(Result)); if(!heapRes){ registrarError("Semántico", "Memoria insuficiente", ctx&&ctx->ambito?ctx->ambito:"Global", self->linea, self->columna); return nuevoErrorResultado(); }
    *heapRes = arr;
    Symbol* s = nuevoVariable(n->id, heapRes, ARRAY); agregarSymbol(ctx, s);
    if(ctx && ctx->ultimoSymbol != s){ free(heapRes); registrarError("Semántico", "Símbolo duplicado", ctx->ambito?ctx->ambito:"Global", self->linea, self->columna); return nuevoErrorResultado(); }
    if(ctx && ctx->ultimoSymbol == s){
        registrarSimbolo(n->id, VARIABLE, ARRAY, arr.numDims, ctx->ambito?ctx->ambito:"Global", self->linea, self->columna);
        actualizarSimboloArray(n->id, arr.tipoElemento, arr.shape, arr.numDims);
    }
    return nuevoValorResultadoVacio();
}

AbstractExpresion* nuevoMultiArrayNewDeclaracion(TipoDato baseTipo, char* id, TipoDato newTipo, AbstractExpresion* dimsLista){
    MultiArrayNewDecl* n = (MultiArrayNewDecl*)malloc(sizeof(MultiArrayNewDecl));
    if(!n) return NULL; memset(n,0,sizeof(*n));
    buildAbstractExpresion(&n->base, interpretMultiArrayNewDecl);
    setTag((AbstractExpresion*)n, "Declaracion array");
    #ifdef YYLTYPE_IS_TRIVIAL
    extern struct YYLTYPE yylloc; n->base.linea= yylloc.first_line; n->base.columna= yylloc.first_column; 
    #endif
    n->baseTipo=baseTipo; n->id=id; n->newTipo=newTipo; n->dims=dimsLista;
    if(dimsLista) agregarHijo((AbstractExpresion*)n, dimsLista);
    return (AbstractExpresion*)n;
}

static Result interpretMultiArrayNewExpr(AbstractExpresion* self, Context* ctx){
    MultiArrayNewExpr* n = (MultiArrayNewExpr*)self;
    int* dims=NULL; int nd = collectInts(n->dims, ctx, &dims);
    if(nd <=0){ registrarError("Semántico", "Dimensiones inválidas en new expresión", ctx&&ctx->ambito?ctx->ambito:"Global", self->linea, self->columna); return nuevoErrorResultado(); }
    Result arr = crearMultiArrayResult(n->baseTipo, nd, dims);
    free(dims);
    return arr;
}

AbstractExpresion* nuevoMultiArrayNewExpr(TipoDato baseTipo, AbstractExpresion* dimsLista){
    MultiArrayNewExpr* n = (MultiArrayNewExpr*)malloc(sizeof(MultiArrayNewExpr));
    if(!n) return NULL; memset(n,0,sizeof(*n));
    buildAbstractExpresion(&n->base, interpretMultiArrayNewExpr);
    setTag((AbstractExpresion*)n, "Nueva expresión array");
    #ifdef YYLTYPE_IS_TRIVIAL
    extern struct YYLTYPE yylloc; n->base.linea= yylloc.first_line; n->base.columna= yylloc.first_column; 
    #endif
    n->baseTipo = baseTipo; n->dims = dimsLista;
    if(dimsLista) agregarHijo((AbstractExpresion*)n, dimsLista);
    return (AbstractExpresion*)n;
}

static Result interpretMultiArrayDeclSinInit(AbstractExpresion* self, Context* ctx){
    MultiArrayDeclSinInit* n = (MultiArrayDeclSinInit*)self;

    Result* descriptor = (Result*)malloc(sizeof(Result));
    if(!descriptor){ registrarError("Semántico", "Memoria insuficiente", ctx&&ctx->ambito?ctx->ambito:"Global", self->linea, self->columna); return nuevoErrorResultado(); }
    *descriptor = nuevoValorResultado(NULL, ARRAY);
    descriptor->esArray = true;
    descriptor->tipoElemento = n->baseTipo;
    descriptor->numDims = n->numDims; 
    descriptor->length = 0;
    descriptor->shape = NULL;
    Symbol* s = nuevoVariable(n->id, descriptor, ARRAY);
    agregarSymbol(ctx, s);
    if(ctx && ctx->ultimoSymbol != s){ free(descriptor); registrarError("Semántico", "Variable duplicada", ctx->ambito?ctx->ambito:"Global", self->linea, self->columna); return nuevoErrorResultado(); }
    if(ctx && ctx->ultimoSymbol == s){ registrarSimbolo(n->id, VARIABLE, ARRAY, n->numDims, ctx->ambito?ctx->ambito:"Global", self->linea, self->columna); }
    return nuevoValorResultadoVacio();
}

AbstractExpresion* nuevoMultiArrayDeclSinInit(TipoDato baseTipo, char* id, int numDims){
    MultiArrayDeclSinInit* n = (MultiArrayDeclSinInit*)malloc(sizeof(MultiArrayDeclSinInit));
    if(!n) return NULL; memset(n,0,sizeof(*n));
    buildAbstractExpresion(&n->base, interpretMultiArrayDeclSinInit);
    setTag((AbstractExpresion*)n, "Declaracion array");
    #ifdef YYLTYPE_IS_TRIVIAL
    extern struct YYLTYPE yylloc; n->base.linea= yylloc.first_line; n->base.columna= yylloc.first_column; 
    #endif
    n->baseTipo=baseTipo; n->id=id; n->numDims = numDims;
    return (AbstractExpresion*)n;
}
