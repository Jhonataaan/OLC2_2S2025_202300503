#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"
#include "aritmeticas.h"
#include "ast/nodos/expresiones/expresiones.h"

#include <stdlib.h>
#include "parser.tab.h"

Result negarAritmeticoInt(Result izquierda, Result derecha) {
    int* res = malloc(sizeof(int));
    *res = - *((int*)izquierda.valor);
    return nuevoValorResultado(res, INT);
}

Result negarAritmeticoFloat(Result izquierda, Result derecha) {
    float* res = malloc(sizeof(float));
    *res = - *((float*)izquierda.valor);
    return nuevoValorResultado(res, FLOAT);
}

Result negarAritmeticoDouble(Result izquierda, Result derecha) {
    double* res = malloc(sizeof(double));
    *res = - *((double*)izquierda.valor);
    return nuevoValorResultado(res, DOUBLE);
}

Result negarAritmeticoChar(Result izquierda, Result derecha) {
    int* res = malloc(sizeof(int));
    int v = *((int*)izquierda.valor);
    *res = -v;
    return nuevoValorResultado(res, INT);
}

Operacion tablaOperacionesUnario[TIPO_COUNT][TIPO_COUNT] = {
    [INT][NULO] = negarAritmeticoInt,
    [FLOAT][NULO] = negarAritmeticoFloat,
    [DOUBLE][NULO] = negarAritmeticoDouble,
    [CHAR][NULO] = negarAritmeticoChar,
};

AbstractExpresion* nuevoUnarioExpresion(AbstractExpresion* expresion) {
    ExpresionLenguaje* unarioExpresion = nuevoExpresionLenguaje(interpretUnarioLenguaje, expresion, NULL);
    unarioExpresion->tablaOperaciones = &tablaOperacionesUnario;
    setTag((AbstractExpresion*)unarioExpresion, "UnarioNegativo");
    extern struct YYLTYPE yylloc;
    unarioExpresion->base.linea = yylloc.first_line;
    unarioExpresion->base.columna = yylloc.first_column;
    return (AbstractExpresion*) unarioExpresion;
}