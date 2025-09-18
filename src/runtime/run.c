#include "runtime/run.h"
#include "context/errores.h"
#include "ast/nodos/builders.h"
#include "ast/nodos/instrucciones/instruccion/funcion.h"
#include "context/tablaSimbolos.h"
#include <string.h>
#include <stdlib.h>

Result interpretLlamadaFuncionExpresion(AbstractExpresion*, Context*);

static int esFuncion(AbstractExpresion* n){ return n && n->tag && strcmp(n->tag,"Funcion")==0; }

void ejecutarPrograma(AbstractExpresion* root, Context* ctx){
    if(!root) return;
    for(size_t i=0;i<root->numHijos;i++){
        AbstractExpresion* hijo = root->hijos[i];
        if(!hijo) continue;
        if(esFuncion(hijo)) {
            hijo->interpret(hijo, ctx);
        } else {
            registrarError("Semántico", "Sentencia o declaración fuera de public static void main()", ctx->ambito?ctx->ambito:"Global", hijo->linea, hijo->columna);
        }
    }
    Symbol* symMain = buscarTablaSimbolos(ctx, "main");
    if(!symMain || symMain->clase != FUNCION){
        registrarError("Semántico", "No se encontró public static void main()", ctx->ambito?ctx->ambito:"Global", root->linea, root->columna);
        return;
    }
    FuncionExpresion* fn = (FuncionExpresion*)symMain->nodo;
    if(!(fn->esPublic==1 && fn->esStatic==1 && symMain->tipo==VOID && symMain->nodo->numHijos==1)){
        registrarError("Semántico", "Firma de main inválida (se requiere public static void main())", ctx->ambito?ctx->ambito:"Global", symMain->nodo->linea, symMain->nodo->columna);
        return;
    }
    AbstractExpresion* llamada = nuevoLlamadaExpresion(strdup("main"), NULL);
    interpretLlamadaFuncionExpresion(llamada, ctx);
    
}
