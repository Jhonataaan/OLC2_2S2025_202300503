#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"
#include "context/errores.h"
#include "ast/nodos/instrucciones/instruccion/declaracion.h"
#include "parser.tab.h" // YYLTYPE, yylloc

#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

static Result interpretForeach(AbstractExpresion* self, Context* context) {
    if (!self || self->numHijos < 3) return nuevoValorResultadoVacio();
    AbstractExpresion* decl = self->hijos[0];
    AbstractExpresion* coleccion = self->hijos[1];
    AbstractExpresion* cuerpo = self->hijos[2];

    Context* loopCtx = nuevoContext(context);
    if (context && context->ambito && strcmp(context->ambito, "Global") != 0) {
        size_t lp = strlen(context->ambito);
        const char* suf = "::Foreach"; size_t ls = strlen(suf);
        char* amb = (char*)malloc(lp + ls + 1);
        if (amb) { memcpy(amb, context->ambito, lp); memcpy(amb+lp, suf, ls+1); setAmbito(loopCtx, amb); free(amb);}    
    } else {
        setAmbito(loopCtx, "Foreach");
    }
    int prevLoop = loopCtx->loopDepth;
    loopCtx->loopDepth = prevLoop + 1;


    Result rDecl = decl->interpret(decl, loopCtx);
    if (rDecl.isError) { loopCtx->loopDepth = prevLoop; return rDecl; }
    Symbol* loopSym = loopCtx->ultimoSymbol;
    if (!loopSym) {
        registrarError("Semántico", "No se pudo crear la variable de foreach", loopCtx->ambito, self->linea, self->columna);
        loopCtx->loopDepth = prevLoop; return nuevoErrorResultado();
    }

    Result rCol = coleccion->interpret(coleccion, context); 
    if (rCol.isError) { loopCtx->loopDepth = prevLoop; return rCol; }

    bool modoArray = rCol.esArray && rCol.tipo == ARRAY;
    bool modoContador = false;

    int total = 0;
    Result* items = NULL;

    if (modoArray) {
        items = (Result*)rCol.valor;
        
    } else if (rCol.tipo == INT || rCol.tipo == CHAR || rCol.tipo == FLOAT || rCol.tipo == DOUBLE) {
        modoContador = true;
        if (rCol.tipo == INT) total = *(int*)rCol.valor;
        else if (rCol.tipo == CHAR) total = *(int*)rCol.valor; /* codepoint char */
        else if (rCol.tipo == FLOAT) total = (int)*(float*)rCol.valor;
        else if (rCol.tipo == DOUBLE) total = (int)*(double*)rCol.valor;
        if (total < 0) total = 0;
    } else {
        registrarError("Semántico", "Foreach requiere array o número como límite", loopCtx->ambito, self->linea, self->columna);
        loopCtx->loopDepth = prevLoop;
        return nuevoErrorResultado();
    }

    if (modoArray) {
        if (!rCol.esArray) {
            registrarError("Semántico", "Colección no es un array válido", loopCtx->ambito, self->linea, self->columna);
            loopCtx->loopDepth = prevLoop; return nuevoErrorResultado();
        }
        if (rCol.numDims >= 2) {
            if (loopSym->tipo != ARRAY) {
                registrarError("Semántico", "Variable de foreach incompatible: se esperaba array al iterar matriz", loopCtx->ambito, self->linea, self->columna);
                loopCtx->loopDepth = prevLoop; return nuevoErrorResultado();
            }
            if (!items && rCol.length > 0) {
                registrarError("Semántico", "Array nulo en foreach", loopCtx->ambito, self->linea, self->columna);
                loopCtx->loopDepth = prevLoop; return nuevoErrorResultado();
            }
            int outer = (rCol.shape && rCol.numDims > 0) ? rCol.shape[0] : 0;
            int stride = 1;
            for (int d = 1; d < rCol.numDims; ++d) stride *= (rCol.shape ? rCol.shape[d] : 0);
            Result* view = (Result*)loopSym->valor;
            for (int i = 0; i < outer; ++i) {
                if (!view) { view = (Result*)malloc(sizeof(Result)); loopSym->valor = view; }
                if (!view) { registrarError("Semántico", "Memoria insuficiente para vista de subarray", loopCtx->ambito, self->linea, self->columna); break; }
                *view = nuevoValorResultado(NULL, ARRAY);
                view->esArray = true;
                view->tipoElemento = rCol.tipoElemento;
                view->numDims = rCol.numDims - 1;
                view->length = stride;
                if (view->shape) { free(view->shape); view->shape = NULL; }
                if (view->numDims > 0) {
                    view->shape = (int*)malloc(sizeof(int) * (size_t)view->numDims);
                    if (!view->shape) { registrarError("Semántico", "Memoria insuficiente para shape de vista", loopCtx->ambito, self->linea, self->columna); break; }
                    for (int d = 0; d < view->numDims; ++d) view->shape[d] = rCol.shape[d+1];
                }
                view->valor = (void*)(items ? &items[i * stride] : NULL);

                Result rBody = cuerpo->interpret(cuerpo, loopCtx);
                if (rBody.isReturn) { loopCtx->loopDepth = prevLoop; return rBody; }
                if (rBody.isBreak) { loopCtx->loopDepth = prevLoop; return nuevoValorResultadoVacio(); }
                if (rBody.isContinue) { continue; }
            }
            loopCtx->loopDepth = prevLoop;
            return nuevoValorResultadoVacio();
        } else {

            if (loopSym->tipo == ARRAY) {
                registrarError("Semántico", "Variable de foreach es array pero la colección es 1D de escalares", loopCtx->ambito, self->linea, self->columna);
                loopCtx->loopDepth = prevLoop; return nuevoErrorResultado();
            }
            total = rCol.length;
            for (int i = 0; i < total; ++i) {
                Result elem = items[i];
                if (!elem.valor && elem.tipo != STRING) {
                    registrarError("Semántico", "Elemento nulo en foreach", loopCtx->ambito, self->linea, self->columna);
                    continue;
                }
                if (loopSym->tipo == elem.tipo) {
                    switch (elem.tipo) {
                        case INT: if(loopSym->valor) *(int*)loopSym->valor = *(int*)elem.valor; break;
                        case FLOAT: if(loopSym->valor) *(float*)loopSym->valor = *(float*)elem.valor; break;
                        case DOUBLE: if(loopSym->valor) *(double*)loopSym->valor = *(double*)elem.valor; break;
                        case BOOLEAN: if(loopSym->valor) *(bool*)loopSym->valor = *(bool*)elem.valor; break;
                        case CHAR: if (loopSym->valor) *(int*)loopSym->valor = *(int*)elem.valor; break;
                        case STRING: loopSym->valor = elem.valor; break;
                        default: break;
                    }
                } else {
                    Result conv = convertirResultado(elem, loopSym->tipo, false);
                    if (conv.tipo == loopSym->tipo && conv.valor && loopSym->valor) {
                        switch (conv.tipo) {
                            case INT: *(int*)loopSym->valor = *(int*)conv.valor; break;
                            case FLOAT: *(float*)loopSym->valor = *(float*)conv.valor; break;
                            case DOUBLE: *(double*)loopSym->valor = *(double*)conv.valor; break;
                            case CHAR: *(int*)loopSym->valor = *(int*)conv.valor; break;
                            default: break;
                        }
                    } else if (conv.tipo != loopSym->tipo) {
                        registrarError("Semántico", "Tipo incompatible en foreach", loopCtx->ambito, self->linea, self->columna);
                    }
                }
                Result rBody = cuerpo->interpret(cuerpo, loopCtx);
                if (rBody.isReturn) { loopCtx->loopDepth = prevLoop; return rBody; }
                if (rBody.isBreak) { loopCtx->loopDepth = prevLoop; return nuevoValorResultadoVacio(); }
                if (rBody.isContinue) { continue; }
            }
            loopCtx->loopDepth = prevLoop;
            return nuevoValorResultadoVacio();
        }
    }

    for (int i = 0; i < total; ++i) {
        if (modoContador) {
            switch (loopSym->tipo) {
                case INT: *(int*)loopSym->valor = i; break;
                case FLOAT: *(float*)loopSym->valor = (float)i; break;
                case DOUBLE: *(double*)loopSym->valor = (double)i; break;
                case CHAR: *(int*)loopSym->valor = i; break;
                default: break;
            }
        }
        Result rBody = cuerpo->interpret(cuerpo, loopCtx);
        if (rBody.isReturn) { loopCtx->loopDepth = prevLoop; return rBody; }
        if (rBody.isBreak) { loopCtx->loopDepth = prevLoop; return nuevoValorResultadoVacio(); }
        if (rBody.isContinue) { continue; }
    }

    loopCtx->loopDepth = prevLoop;
    return nuevoValorResultadoVacio();
}

AbstractExpresion* nuevoForeachExpresion(AbstractExpresion* declVar, AbstractExpresion* coleccionExpr, AbstractExpresion* cuerpo) {
    AbstractExpresion* n = malloc(sizeof(AbstractExpresion));
    if (!n) return NULL;
    buildAbstractExpresion(n, interpretForeach);
    setTag(n, "Foreach");
    extern struct YYLTYPE yylloc;
    n->linea = yylloc.first_line;
    n->columna = yylloc.first_column;
    agregarHijo(n, declVar);
    agregarHijo(n, coleccionExpr);
    agregarHijo(n, cuerpo);
    return n;
}
