#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"
#include "context/errores.h"
#include "llamadaFuncion.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "parser.tab.h"

static void liberarContextFuncion(Context* ctx) {
    (void)ctx; 
}

Result interpretLlamadaFuncionExpresion(AbstractExpresion* self, Context* context) {
    LlamadaFuncionExpresion* nodo = (LlamadaFuncionExpresion*) self;
    Symbol* symbolEncontrado = buscarTablaSimbolos(context, nodo->id);
    if (!symbolEncontrado || symbolEncontrado->clase != FUNCION) {
        char msg[256]; snprintf(msg, sizeof(msg), "Función no declarada '%s'", nodo->id);
        registrarError("Semántico", msg, context && context->ambito ? context->ambito : "Global", self->linea, self->columna);
        return nuevoValorResultadoVacio();
    }

    Context* contextFuncion = nuevoContext(context->global);
    if (symbolEncontrado->nombre && strcmp(symbolEncontrado->nombre, "main") == 0) {
        contextFuncion->runtimeRecording = true;
    } else {
        contextFuncion->runtimeRecording = false;
    }
    contextFuncion->currentFunctionReturnType = symbolEncontrado->tipo;
    contextFuncion->currentFunctionName = symbolEncontrado->nombre;
    contextFuncion->functionSawReturn = false;
    const char* nm = symbolEncontrado->nombre ? symbolEncontrado->nombre : "anon";
    size_t ln = strlen(nm); const char* pref = "Funcion "; size_t lp = strlen(pref);
    char* amb = (char*)malloc(lp + ln + 1);
    if (amb) { memcpy(amb, pref, lp); memcpy(amb+lp, nm, ln+1); setAmbito(contextFuncion, amb); free(amb);}  

    int idxBloque = 0; 
    if (symbolEncontrado->nodo->numHijos > 1) {
        AbstractExpresion* listaParametros = symbolEncontrado->nodo->hijos[0];
        AbstractExpresion* listaArgumentos = (self->numHijos > 0) ? self->hijos[0] : NULL;
        size_t nParams = listaParametros->numHijos;
        size_t nArgs = listaArgumentos ? listaArgumentos->numHijos : 0;
        if (nParams != nArgs) {
            char msg[256]; snprintf(msg, sizeof(msg), "Cantidad de argumentos (%zu) no coincide con parámetros (%zu) en '%s'", nArgs, nParams, nodo->id);
            registrarError("Semántico", msg, context && context->ambito ? context->ambito : "Global", self->linea, self->columna);
            liberarContextFuncion(contextFuncion); return nuevoValorResultadoVacio();
        }
        for (size_t i = 0; i < nParams; ++i) {

            (void)listaParametros->hijos[i]->interpret(listaParametros->hijos[i], contextFuncion);
            Result resultadoArgumento = listaArgumentos->hijos[i]->interpret(listaArgumentos->hijos[i], context);
            Symbol* paramSym = contextFuncion->ultimoSymbol;
            if (!paramSym) { liberarContextFuncion(contextFuncion); return nuevoValorResultadoVacio(); }

            if (paramSym->tipo == ARRAY) {

                if (resultadoArgumento.tipo != ARRAY || !resultadoArgumento.esArray) {
                    registrarError("Semántico", "Se esperaba un array como argumento", context && context->ambito ? context->ambito : "Global", self->linea, self->columna);
                    liberarContextFuncion(contextFuncion); return nuevoValorResultadoVacio();
                }
                if (paramSym->valor == NULL) {
                    paramSym->valor = malloc(sizeof(Result));
                    if (!paramSym->valor) { liberarContextFuncion(contextFuncion); return nuevoValorResultadoVacio(); }
                }
                *(Result*)paramSym->valor = resultadoArgumento;
            } else {
                if (paramSym->tipo != resultadoArgumento.tipo) {
                    char msg[256]; snprintf(msg, sizeof(msg), "Tipo de argumento #%zu no coincide en llamada a '%s' (esperado %s, recibido %s)", i+1, nodo->id, labelTipoDato[paramSym->tipo], labelTipoDato[resultadoArgumento.tipo]);
                    registrarError("Semántico", msg, context && context->ambito ? context->ambito : "Global", self->linea, self->columna);
                    liberarContextFuncion(contextFuncion); return nuevoValorResultadoVacio();
                }
                if (paramSym->valor == NULL) {
                    switch (paramSym->tipo) {
                        case INT: paramSym->valor = malloc(sizeof(int)); break;
                        case FLOAT: paramSym->valor = malloc(sizeof(float)); break;
            case DOUBLE: paramSym->valor = malloc(sizeof(double)); break;
                        case CHAR: paramSym->valor = malloc(sizeof(int)); break;
                        case BOOLEAN: paramSym->valor = malloc(sizeof(bool)); break;
                        case STRING: paramSym->valor = NULL; break; /* strings se comparten (char*) */
                        default: break;
                    }
                }
                if (paramSym->tipo == STRING) {
                    paramSym->valor = resultadoArgumento.valor;
                } else if (paramSym->valor) {
                    switch (paramSym->tipo) {
                        case INT: *(int*)paramSym->valor = *(int*)resultadoArgumento.valor; break;
                        case FLOAT: *(float*)paramSym->valor = *(float*)resultadoArgumento.valor; break;
                        case DOUBLE: *(double*)paramSym->valor = *(double*)resultadoArgumento.valor; break;
                        case CHAR: *(int*)paramSym->valor = *(int*)resultadoArgumento.valor; break;
                        case BOOLEAN: *(bool*)paramSym->valor = *(bool*)resultadoArgumento.valor; break;
                        default: break;
                    }
                } else {
                    paramSym->valor = resultadoArgumento.valor;
                }
            }
        }
        idxBloque = 1;
    } else {
        if (self->numHijos > 0) {
            char msg[256]; snprintf(msg, sizeof(msg), "La función '%s' no recibe argumentos", nodo->id);
            registrarError("Semántico", msg, context && context->ambito ? context->ambito : "Global", self->linea, self->columna);
            liberarContextFuncion(contextFuncion); return nuevoValorResultadoVacio();
        }
    }

    Result resultadoFuncion = symbolEncontrado->nodo->hijos[idxBloque]->interpret(symbolEncontrado->nodo->hijos[idxBloque], contextFuncion);

    if (symbolEncontrado->tipo == VOID) {

        if (resultadoFuncion.isReturn && resultadoFuncion.tipo != NULO && resultadoFuncion.tipo != VOID) {
            char msg[256]; snprintf(msg, sizeof(msg), "Return con valor en función void '%s'", nodo->id);
            registrarError("Semántico", msg, context && context->ambito ? context->ambito : "Global", self->linea, self->columna);
        }
        return nuevoValorResultadoVacio();
    }

    if (resultadoFuncion.isReturn) {
    if (resultadoFuncion.tipo != symbolEncontrado->tipo) {
            char msg[256]; snprintf(msg, sizeof(msg), "Tipo de retorno (%s) no coincide con la función '%s' (%s)", labelTipoDato[resultadoFuncion.tipo], nodo->id, labelTipoDato[symbolEncontrado->tipo]);
            registrarError("Semántico", msg, context && context->ambito ? context->ambito : "Global", self->linea, self->columna);
            return nuevoValorResultadoVacio();
        }
    contextFuncion->functionSawReturn = true;
        return resultadoFuncion;
    } else {

    char msg[256]; snprintf(msg, sizeof(msg), "Función '%s' finaliza sin return", nodo->id);
    registrarError("Semántico", msg, context && context->ambito ? context->ambito : "Global", self->linea, self->columna);
    return nuevoValorResultadoVacio();
    }
}


AbstractExpresion* nuevoLlamadaExpresion(char* id, AbstractExpresion* listaExpresiones) {

    LlamadaFuncionExpresion* nodo = malloc(sizeof(LlamadaFuncionExpresion));
    if (!nodo) return NULL;

    buildAbstractExpresion(&nodo->base, interpretLlamadaFuncionExpresion);
    setTag((AbstractExpresion*)nodo, "LlamadaFuncion");

    extern struct YYLTYPE yylloc;
    nodo->base.linea = yylloc.first_line;
    nodo->base.columna = yylloc.first_column;
    nodo->id = id;

    if (listaExpresiones) agregarHijo((AbstractExpresion*) nodo, listaExpresiones);
    return (AbstractExpresion*) nodo;
}