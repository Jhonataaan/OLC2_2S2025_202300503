#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"
#include "aritmeticas.h"
#include "ast/nodos/expresiones/expresiones.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "parser.tab.h"

Result sumarIntInt(Result izquierda, Result derecha) {
    int* res = malloc(sizeof(int));
    *res =  *((int*) izquierda.valor) + *((int*) derecha.valor);
    return nuevoValorResultado(res, INT);
}

Result sumarFloatFloat(Result izquierda, Result derecha) {
    float* res = malloc(sizeof(float));
    *res = *((float*)izquierda.valor) + *((float*)derecha.valor);
    return nuevoValorResultado(res, FLOAT);
}

Result sumarIntFloat(Result izquierda, Result derecha) {
    float* res = malloc(sizeof(float));
    *res = *((int*)izquierda.valor) + *((float*)derecha.valor);
    return nuevoValorResultado(res, FLOAT);
}

Result sumarFloatInt(Result izquierda, Result derecha) {
    float* res = malloc(sizeof(float));
    *res = *((float*)izquierda.valor) + *((int*)derecha.valor);
    return nuevoValorResultado(res, FLOAT);
}

Operacion tablaOperacionesSuma[TIPO_COUNT][TIPO_COUNT] = {
    [INT][INT] = sumarIntInt,
    [FLOAT][FLOAT] = sumarFloatFloat,
    [INT][FLOAT] = sumarIntFloat,
    [FLOAT][INT] = sumarFloatInt,
};

static char* toStringValue(Result r) {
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
            if (cp == 0) return strdup("\\0000");
            if (cp < 0) cp = 0; if (cp > 0x10FFFF) cp = 0xFFFD;
            unsigned char buf[5]; int len=0;
                if (cp <= 0x7F) {
                    buf[0]= (unsigned char)cp; 
                    len=1; 
                }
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

static Result sumarConcatGenerico(Result izquierda, Result derecha) {
    if (izquierda.isError || derecha.isError) {
        return nuevoErrorResultado();
    }
    char* ls = toStringValue(izquierda);
    char* rs = toStringValue(derecha);
    size_t ln = strlen(ls), rn = strlen(rs);
    char* out = malloc(ln + rn + 1);
    memcpy(out, ls, ln);
    memcpy(out + ln, rs, rn);
    out[ln + rn] = '\0';
    free(ls); free(rs);
    return nuevoValorResultado(out, STRING);
}

static bool suma_concat_inited = false;
static void ensure_tabla_suma_concat(void) {
    if (suma_concat_inited) return;
    for (int t = 0; t < TIPO_COUNT; ++t) {
        tablaOperacionesSuma[STRING][t] = sumarConcatGenerico;
        tablaOperacionesSuma[t][STRING] = sumarConcatGenerico;
    }

    tablaOperacionesSuma[STRING][NULO] = sumarConcatGenerico;
    tablaOperacionesSuma[NULO][STRING] = sumarConcatGenerico;
    suma_concat_inited = true;
}

static Result interpretSuma(AbstractExpresion* self, Context* context) {
    ExpresionLenguaje* nodo = (ExpresionLenguaje*) self;
    Result izquierda = calcularResultadoIzquierdo(nodo, context);
    Result derecha = calcularResultadoDerecho(nodo, context);
    if (izquierda.isError || derecha.isError) {
        return nuevoErrorResultado();
    }
    if (izquierda.tipo == STRING || derecha.tipo == STRING) {
        ensure_tabla_suma_concat();
        return sumarConcatGenerico(izquierda, derecha);
    }

    bool leftNum = (izquierda.tipo == CHAR || izquierda.tipo == INT || izquierda.tipo == FLOAT || izquierda.tipo == DOUBLE);
    bool rightNum = (derecha.tipo == CHAR || derecha.tipo == INT || derecha.tipo == FLOAT || derecha.tipo == DOUBLE);
    if (leftNum && rightNum) {
        TipoDato target = izquierda.tipo > derecha.tipo ? izquierda.tipo : derecha.tipo;

        Result li = convertirResultado(izquierda, target, false);
        Result rd = convertirResultado(derecha, target, false);
        switch (target) {
            case INT: {
                int* res = malloc(sizeof(int));
                *res = *((int*)li.valor) + *((int*)rd.valor);
                return nuevoValorResultado(res, INT);
            }
            case FLOAT: {
                float* res = malloc(sizeof(float));
                *res = *((float*)li.valor) + *((float*)rd.valor);
                return nuevoValorResultado(res, FLOAT);
            }
            case DOUBLE: {
                double* res = malloc(sizeof(double));

                *res = *((double*)li.valor) + *((double*)rd.valor);
                return nuevoValorResultado(res, DOUBLE);
            }
            default:
                break;
        }
    }
    Operacion op = (*nodo->tablaOperaciones)[izquierda.tipo][derecha.tipo];
    if (op == NULL) {
        printf("Operación no soportada para los tipos %s, %s\n", 
            labelTipoDato[izquierda.tipo], labelTipoDato[derecha.tipo]);
        return nuevoValorResultadoVacio();
    }
    return op(izquierda, derecha);
}

//builders.h
AbstractExpresion* nuevoSumaExpresion(AbstractExpresion* izquierda, AbstractExpresion* derecha) {
    ExpresionLenguaje* sumaExpresion = nuevoExpresionLenguaje(interpretSuma, izquierda, derecha);
    setTag((AbstractExpresion*)sumaExpresion, "Suma");
    extern struct YYLTYPE yylloc;
    ((AbstractExpresion*)sumaExpresion)->linea = yylloc.first_line;
    ((AbstractExpresion*)sumaExpresion)->columna = yylloc.first_column;
    ensure_tabla_suma_concat();
    sumaExpresion->tablaOperaciones = &tablaOperacionesSuma;
    return (AbstractExpresion*) sumaExpresion;
}
