#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "parser.tab.h"

static char* toStringValueGeneric(Result r) {
    switch (r.tipo) {
        case STRING: {
            if (!r.valor) return strdup("null");
            return strdup((char*)r.valor);
        }
        case BOOLEAN: {
            bool b = *(bool*)r.valor;
            return strdup(b ? "true" : "false");
        }
        case CHAR: {
            int cp = *(int*)r.valor;
            if (cp < 0) { cp = 0; }
            if (cp > 0x10FFFF) { cp = 0xFFFD; }
            unsigned char buf[5]; int len=0;
            if (cp == 0) { return strdup("\\0000"); }
            if (cp <= 0x7F) { buf[0]= (unsigned char)cp; len=1; }
            else if (cp <= 0x7FF) { buf[0]=0xC0|(cp>>6); buf[1]=0x80|(cp&0x3F); len=2; }
            else if (cp <= 0xFFFF) { buf[0]=0xE0|(cp>>12); buf[1]=0x80|((cp>>6)&0x3F); buf[2]=0x80|(cp&0x3F); len=3; }
            else { buf[0]=0xF0|(cp>>18); buf[1]=0x80|((cp>>12)&0x3F); buf[2]=0x80|((cp>>6)&0x3F); buf[3]=0x80|(cp&0x3F); len=4; }
            buf[len]='\0';
            return strdup((char*)buf);
        }
        case INT: {
            char buf[32];
            snprintf(buf, sizeof(buf), "%d", *(int*)r.valor);
            return strdup(buf);
        }
        case FLOAT: {
            char buf[64];
            snprintf(buf, sizeof(buf), "%f", *(float*)r.valor);
            return strdup(buf);
        }
        case DOUBLE: {
            char buf[64];
            snprintf(buf, sizeof(buf), "%lf", *(double*)r.valor);
            return strdup(buf);
        }
        case NULO:
        default:
            return strdup("null");
    }
}

static Result interpretStringValueOf(AbstractExpresion* self, Context* context) {
    AbstractExpresion* arg = self->hijos[0];
    Result r = arg->interpret(arg, context);
    if (r.isError) {
        return nuevoErrorResultado();
    }
    char* s = toStringValueGeneric(r);
    return nuevoValorResultado(s, STRING);
}

AbstractExpresion* nuevoStringValueOfExpresion(AbstractExpresion* expr) {
    AbstractExpresion* n = malloc(sizeof(AbstractExpresion));
    if (!n) return NULL;
    buildAbstractExpresion(n, interpretStringValueOf);
    if (expr) agregarHijo(n, expr);
    setTag(n, "StringValueOf");
    extern struct YYLTYPE yylloc;
    n->linea = yylloc.first_line;
    n->columna = yylloc.first_column;
    return n;
}