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

static int esEnteroStr(const char* s){
    if(!s||!*s) return 0;
    int i=0; if(s[0]=='+'||s[0]=='-'){ if(!s[1]) return 0; i=1; }
    for(;s[i];++i){ if(!isdigit((unsigned char)s[i])) return 0; }
    return 1;
}

static Result interpretParseInt(AbstractExpresion* self, Context* context){
    AbstractExpresion* arg = self->hijos[0];
    Result r = arg->interpret(arg, context);
    if(r.isError) return nuevoErrorResultado();
    if(r.tipo != STRING){
        char msg[128]; snprintf(msg,sizeof(msg),"Integer.parseInt espera STRING, recibió %s", labelTipoDato[r.tipo]);
        registrarError("Semántico", msg, context&&context->ambito?context->ambito:"Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    const char* txt = (const char*)r.valor;
    if(!esEnteroStr(txt)){
        char msg[160]; snprintf(msg,sizeof(msg),"Cadena no numérica para parseInt: '%s'", txt?txt:"null");
        registrarError("Semántico", msg, context&&context->ambito?context->ambito:"Global", self->linea, self->columna);
        return nuevoErrorResultado();
    }
    int* v = malloc(sizeof(int)); if(!v) return nuevoErrorResultado();
    *v = atoi(txt);
    return nuevoValorResultado(v, INT);
}

AbstractExpresion* nuevoParseIntExpresion(AbstractExpresion* expr){
    AbstractExpresion* n = malloc(sizeof(AbstractExpresion));
    if(!n) return NULL;
    buildAbstractExpresion(n, interpretParseInt);
    if(expr) agregarHijo(n, expr);
    setTag(n, "ParseInt");
    extern struct YYLTYPE yylloc;
    n->linea = yylloc.first_line;
    n->columna = yylloc.first_column;
    return n;
}
