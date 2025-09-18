#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"
#include "context/errores.h"
#include "asignacion.h"

#include <stdlib.h>
#include <stdio.h>
#include "parser.tab.h"

Result interpretAsignacionExpresion(AbstractExpresion* self, Context* context) {
    AsignacionExpresion* nodo = (AsignacionExpresion*) self;
    Symbol* sym = buscarTablaSimbolos(context, nodo->nombre);
    if (!sym) {
        printf("Asignacion a variable no declarada '%s'\n", nodo->nombre);
    char msg1[256]; snprintf(msg1, sizeof(msg1), "Asignación a variable no declarada '%s'", nodo->nombre);
    registrarError("Semántico", msg1,
               context && context->ambito ? context->ambito : "Global",
               self->linea, self->columna);
        return nuevoValorResultadoVacio();
    }
    if (sym->clase == CONSTANT) {
        printf("No se puede asignar a la constante '%s'\n", nodo->nombre);
    char msg2[256]; snprintf(msg2, sizeof(msg2), "No se puede asignar a la constante '%s'", nodo->nombre);
    registrarError("Semántico", msg2,
               context && context->ambito ? context->ambito : "Global",
               self->linea, self->columna);
        return nuevoValorResultadoVacio();
    }
    // Evaluar RHS
    Result r = self->hijos[0]->interpret(self->hijos[0], context);
    if (sym->tipo == ARRAY && r.tipo == ARRAY) {

        Result* current = (Result*)sym->valor; 
        bool currentEmptyDescriptor = false;
        if(current && current->esArray && current->length==0 && current->shape==NULL){

            currentEmptyDescriptor = true;
        }

        if(current && current->esArray && !currentEmptyDescriptor){
            bool oneDResize = (current->numDims==1 && r.numDims==1 && current->tipoElemento==r.tipoElemento);
            if(!oneDResize){
                if(current->numDims != r.numDims){
                    registrarError("Semántico", "Reasignación array con distinto número de dimensiones", context&&context->ambito?context->ambito:"Global", self->linea, self->columna);
                    return nuevoValorResultadoVacio();
                }

                for(int i=0;i<current->numDims;i++){
                    int a = current->shape?current->shape[i]:0;
                    int b = r.shape?r.shape[i]:0;
                    if(a!=b){
                        registrarError("Semántico", "Reasignación array con shape diferente", context&&context->ambito?context->ambito:"Global", self->linea, self->columna);
                        return nuevoValorResultadoVacio();
                    }
                }
                if(current->tipoElemento != r.tipoElemento){
                    registrarError("Semántico", "Reasignación array con distinto tipo de elemento", context&&context->ambito?context->ambito:"Global", self->linea, self->columna);
                    return nuevoValorResultadoVacio();
                }
            } else {
            
            }
        }

        if(current && currentEmptyDescriptor){

            *current = r; 

            return nuevoValorResultadoVacio();
        }

        if(current && current->esArray){
            extern void freeArrayResult(Result*); /* prototipo */
            freeArrayResult(current);
        }

        Result* heapRes = (Result*)malloc(sizeof(Result));
        if(!heapRes){ registrarError("Semántico", "Memoria insuficiente en reasignación array", context&&context->ambito?context->ambito:"Global", self->linea, self->columna); return nuevoValorResultadoVacio(); }
        *heapRes = r; /* items y shape adoptados */
    sym->valor = heapRes;
    } else if (r.tipo == sym->tipo || (r.tipo == NULO && sym->tipo == STRING)) {
        sym->valor = r.valor;
    } else {

        Result conv = convertirResultado(r, sym->tipo, false);
        if (conv.tipo == sym->tipo) {
            sym->valor = conv.valor;
        } else {
            printf("Tipos incompatibles en asignacion a '%s'\n", nodo->nombre);
            char msg3[256]; snprintf(msg3, sizeof(msg3), "Tipos incompatibles en asignación a '%s'", nodo->nombre);
            registrarError("Semántico", msg3,
                           context && context->ambito ? context->ambito : "Global",
                           self->linea, self->columna);
        }
    }
    return nuevoValorResultadoVacio();
}

AbstractExpresion* nuevoAsignacionExpresion(char* nombre, AbstractExpresion* valorExpr) {
    AsignacionExpresion* nodo = malloc(sizeof(AsignacionExpresion));
    if (!nodo) return NULL;
    buildAbstractExpresion(&nodo->base, interpretAsignacionExpresion);
    setTag((AbstractExpresion*)nodo, "Asignacion");
    /* Ubicación */
    extern struct YYLTYPE yylloc;
    nodo->base.linea = yylloc.first_line;
    nodo->base.columna = yylloc.first_column;
    nodo->nombre = nombre;
    if (valorExpr) agregarHijo((AbstractExpresion*)nodo, valorExpr);
    return (AbstractExpresion*) nodo;
}
