#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"
#include "parser.tab.h" // YYLTYPE, yylloc
#include "print.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>


/* ===================== UTILIDADES DE IMPRESION N-D ===================== */
static void printIndent(FILE* f, int level){
    for(int i=0;i<level;i++) fputs("  ", f); /* 2 espacios por nivel */
}

static void printScalarValue(FILE* f, Result e){
    switch(e.tipo) {
        case INT: fprintf(f, "%d", e.valor? *(int*)e.valor:0); break;
        case FLOAT: fprintf(f, "%g", e.valor? *(float*)e.valor:0.0f); break;
        case DOUBLE: fprintf(f, "%g", e.valor? *(double*)e.valor:0.0); break;
        case BOOLEAN: fprintf(f, "%s", (e.valor && *(bool*)e.valor)?"true":"false"); break;
        case CHAR: {
            int cp = e.valor? *(int*)e.valor : 0;
            if (cp < 0) cp = 0; if (cp > 0x10FFFF) cp = 0xFFFD;
            unsigned char buf[5]; int len=0; buf[0]='\0';
            if (cp <= 0x7F) { buf[0]= (unsigned char)cp; len=1; }
            else if (cp <= 0x7FF) { buf[0]=0xC0|(cp>>6); buf[1]=0x80|(cp&0x3F); len=2; }
            else if (cp <= 0xFFFF) { buf[0]=0xE0|(cp>>12); buf[1]=0x80|((cp>>6)&0x3F); buf[2]=0x80|(cp&0x3F); len=3; }
            else { buf[0]=0xF0|(cp>>18); buf[1]=0x80|((cp>>12)&0x3F); buf[2]=0x80|((cp>>6)&0x3F); buf[3]=0x80|(cp&0x3F); len=4; }
            buf[len]='\0';
            fprintf(f, "'%s'", buf);
            break;
        }
        case STRING: fprintf(f, "%s", e.valor? (char*)e.valor : ""); break;
        case NULO: fprintf(f, "null"); break;
        default: fprintf(f, "?"); break;
    }
}
static void printArrayRec(FILE* f, const Result* items, const int* shape, const int* strides, int numDims, int dimIndex, int offset, int indent){
    if(numDims <= 0){ fprintf(f, "[]"); return; }
    if(shape[dimIndex] == 0){ fprintf(f, "[]"); return; }
    if(dimIndex == numDims - 1){
        /* dimension final: imprimir fila 1D inline */
        fputc('[', f);
        for(int j=0;j<shape[dimIndex];j++){
            if(j) fputc(',', f);
            Result e = items[offset + j];
            printScalarValue(f, e);
        }
        fputc(']', f);
        return;
    }

    fputs("[\n", f);
    for(int i=0;i<shape[dimIndex];i++){
        printIndent(f, indent+1);
        int childOffset = offset + i * strides[dimIndex];
        printArrayRec(f, items, shape, strides, numDims, dimIndex+1, childOffset, indent+1);
        if(i < shape[dimIndex]-1) fputs(",\n", f); else fputc('\n', f);
    }
    printIndent(f, indent);
    fputc(']', f);
}

static void printArrayND(FILE* f, Result arrayRes){
    if(!arrayRes.esArray || arrayRes.numDims <= 0){ fprintf(f, "[]\n"); return; }
    if(arrayRes.numDims == 1){
        Result* items = (Result*)arrayRes.valor;
        fputc('[', f);
        for(int i=0;i<arrayRes.length;i++){
            if(i) fputc(',', f);
            printScalarValue(f, items[i]);
        }
        fputs("]\n", f);
        return;
    }
    int n = arrayRes.numDims;
    int* strides = (int*)malloc(sizeof(int)* (size_t)n);
    if(!strides){ fprintf(f, "[mem_error]\n"); return; }
    strides[n-1] = 1;
    for(int i=n-2;i>=0;i--){ strides[i] = strides[i+1] * arrayRes.shape[i+1]; }
    Result* items = (Result*)arrayRes.valor;
    printArrayRec(f, items, arrayRes.shape, strides, n, 0, 0, 0);
    fputc('\n', f);
    free(strides);
}
Result interpretPrintExpresion(AbstractExpresion* self, Context* context) {

    AbstractExpresion* listaExpresiones = self->hijos[0];
    if (listaExpresiones->numHijos == 0) {

        fprintf(context->global->archivo, "\n");
        return nuevoValorResultadoVacio();
    }
    for (size_t i = 0; i < listaExpresiones->numHijos; ++i) {
        Result result = listaExpresiones->hijos[i]->interpret(listaExpresiones->hijos[i], context);
        if (result.isError) {
            continue;
        }
        switch (result.tipo) {
            case BOOLEAN:
                fprintf(context->global->archivo, "%s\n", (*(bool*)result.valor) ? "true" : "false");
                break;
            case ARRAY: {
                printArrayND(context->global->archivo, result);
                break;
            }
            case STRING: {

                char* s = (char*) result.valor;
                if (!s) { fprintf(context->global->archivo, "null\n"); break; }
                size_t n = strlen(s);
                char* norm = malloc(n + 1);
                size_t w = 0;
                for (size_t r = 0; r < n; ++r) {
                    if (s[r] == '\r') {
                        if (r + 1 < n && s[r + 1] == '\n') r++;
                        norm[w++] = '\n';
                    } else if (s[r] == '\n') {
                        norm[w++] = '\n';
                    } else {
                        norm[w++] = s[r];
                    }
                }
                norm[w] = '\0';
                fprintf(context->global->archivo, "%s\n", norm);
                free(norm);
                break;
            }
            case INT:
                fprintf(context->global->archivo, "%d\n", *(int*)result.valor);
                break;
            case FLOAT:
                fprintf(context->global->archivo, "%f\n", *(float*)result.valor);
                break;
            case DOUBLE:
                fprintf(context->global->archivo, "%lf\n", *(double*)result.valor);
                break;
            case CHAR: {
                int cp = *(int*)result.valor;
                if (cp == 0) { fprintf(context->global->archivo, "\\0000\n"); break; }
                unsigned char buf[5]; int len=0;
                if (cp < 0) cp = 0; if (cp > 0x10FFFF) cp = 0xFFFD;
                if (cp <= 0x7F) { buf[0]= (unsigned char)cp; len=1; }
                else if (cp <= 0x7FF) { buf[0]=0xC0|(cp>>6); buf[1]=0x80|(cp&0x3F); len=2; }
                else if (cp <= 0xFFFF) { buf[0]=0xE0|(cp>>12); buf[1]=0x80|((cp>>6)&0x3F); buf[2]=0x80|(cp&0x3F); len=3; }
                else { buf[0]=0xF0|(cp>>18); buf[1]=0x80|((cp>>12)&0x3F); buf[2]=0x80|((cp>>6)&0x3F); buf[3]=0x80|(cp&0x3F); len=4; }
                buf[len]='\0';
                fprintf(context->global->archivo, "%s\n", buf);
                break;
            }
            case NULO:
                fprintf(context->global->archivo, "null\n");
                break;
            default:
                fprintf(context->global->archivo, "Tipo no implementado\n");
        }
    }
    return nuevoValorResultadoVacio();
}

AbstractExpresion* nuevoPrintExpresion(AbstractExpresion* listaExpresiones) {

    PrintExpresion* nodo = malloc(sizeof(PrintExpresion));
    if (!nodo) return NULL;

    buildAbstractExpresion(&nodo->base, interpretPrintExpresion);
    setTag((AbstractExpresion*)nodo, "Print");
    extern struct YYLTYPE yylloc;
    nodo->base.linea = yylloc.first_line;
    nodo->base.columna = yylloc.first_column;

    if (listaExpresiones) agregarHijo((AbstractExpresion*) nodo, listaExpresiones);
    return (AbstractExpresion*) nodo;
}