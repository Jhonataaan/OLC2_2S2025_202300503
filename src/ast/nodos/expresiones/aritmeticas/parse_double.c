#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"
#include "context/errores.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "parser.tab.h"

static int esDoubleStr(const char* s){
    if(!s||!*s) return 0;
    int i=0; if(s[0]=='+'||s[0]=='-') { if(!s[1]) return 0; i=1; }
    int tienePunto=0; int tieneDig=0; int tieneExp=0;
    for(; s[i]; ++i){
        char c=s[i];
        if(isdigit((unsigned char)c)){ tieneDig=1; continue; }
        if(c=='.'){ if(tienePunto) return 0; tienePunto=1; continue; }
        if(c=='e'||c=='E'){
            if(tieneExp) return 0; tieneExp=1; if(!s[i+1]) return 0; if(s[i+1]=='+'||s[i+1]=='-') { if(!s[i+2]) return 0; i++; } continue;
        }
        return 0;
    }
    return tieneDig; 
}

static Result interpretParseDouble(AbstractExpresion* self, Context* context){
    AbstractExpresion* arg=self->hijos[0];
    Result r=arg->interpret(arg, context);
    if(r.isError) return nuevoErrorResultado();
    if(r.tipo!=STRING){
        char msg[128]; snprintf(msg,sizeof(msg),"Double.parseDouble espera STRING, recibió %s", labelTipoDato[r.tipo]);
        registrarError("Semántico", msg, context&&context->ambito?context->ambito:"Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    const char* txt=(const char*)r.valor;
    if(!esDoubleStr(txt)){
        char msg[160]; snprintf(msg,sizeof(msg),"Formato no válido para parseDouble: '%s'", txt?txt:"null");
        registrarError("Semántico", msg, context&&context->ambito?context->ambito:"Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    double* v=malloc(sizeof(double)); if(!v) return nuevoErrorResultado();
    *v = strtod(txt, NULL);
    return nuevoValorResultado(v, DOUBLE);
}

AbstractExpresion* nuevoParseDoubleExpresion(AbstractExpresion* expr){
    AbstractExpresion* n = malloc(sizeof(AbstractExpresion));
    if(!n) return NULL;
    buildAbstractExpresion(n, interpretParseDouble);
    if(expr) agregarHijo(n, expr);
    setTag(n, "ParseDouble");
    extern struct YYLTYPE yylloc;
    n->linea = yylloc.first_line;
    n->columna = yylloc.first_column;
    return n;
}
