#ifndef ARITMETICAS_H
#define ARITMETICAS_H

#include "ast/AbstractExpresion.h"
#include "context/result.h"
#include "context/context.h"
#include "ast/nodos/expresiones/expresiones.h"

/* SUMA */
Result sumarIntInt(Result, Result);
Result sumarFloatFloat(Result, Result);
Result sumarIntFloat(Result, Result);
Result sumarFloatInt(Result, Result);

extern Operacion tablaOperacionesSuma[TIPO_COUNT][TIPO_COUNT];

/* RESTA */
Result restaIntInt(Result, Result);
Result restaFloatFloat(Result, Result);
Result restaIntFloat(Result, Result);
Result restaFloatInt(Result, Result);

extern Operacion tablaOperacionesResta[TIPO_COUNT][TIPO_COUNT];

/* MULTIPLICACION */
extern Operacion tablaOperacionesMult[TIPO_COUNT][TIPO_COUNT];
AbstractExpresion* nuevoMultiplicacionExpresion(AbstractExpresion* izquierda, AbstractExpresion* derecha);

/* DIVISION */
extern Operacion tablaOperacionesDiv[TIPO_COUNT][TIPO_COUNT];
AbstractExpresion* nuevoDivisionExpresion(AbstractExpresion* izquierda, AbstractExpresion* derecha);

/* UNARIO */
Result negarAritmeticoInt(Result, Result);
Result negarAritmeticoFloat(Result, Result);

extern Operacion tablaOperacionesUnario[TIPO_COUNT][TIPO_COUNT];

#endif