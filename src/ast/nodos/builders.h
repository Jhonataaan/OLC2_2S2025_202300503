#ifndef BUILDERS_H
#define BUILDERS_H

#include "ast/AbstractExpresion.h"

AbstractExpresion* nuevoInstruccionesExpresion(void);
AbstractExpresion* nuevoPrintExpresion(AbstractExpresion* listaExpresiones);
AbstractExpresion* nuevoPrimitivoExpresion(char* valor, char tipo);
AbstractExpresion* nuevoListaExpresiones(void);
AbstractExpresion* nuevoDeclaracionVariables(TipoDato, char* nombre, AbstractExpresion* expresion);
AbstractExpresion* nuevoDeclaracionConstante(TipoDato tipo, char* nombre, AbstractExpresion* expresion);
AbstractExpresion* nuevoAsignacionExpresion(char* nombre, AbstractExpresion* valorExpr);
AbstractExpresion* nuevoIdentificadorExpresion(char* nombre);
//AbstractExpresion* nuevoExpresionLenguaje(char op, AbstractExpresion* izquierda, AbstractExpresion* derecha);

/*
    Builds expresiones
*/
AbstractExpresion* nuevoSumaExpresion(AbstractExpresion* izquierda, AbstractExpresion* derecha);
AbstractExpresion* nuevoRestaExpresion(AbstractExpresion* izquierda, AbstractExpresion* derecha);
AbstractExpresion* nuevoMultiplicacionExpresion(AbstractExpresion* izquierda, AbstractExpresion* derecha);
AbstractExpresion* nuevoDivisionExpresion(AbstractExpresion* izquierda, AbstractExpresion* derecha);
AbstractExpresion* nuevoModuloExpresion(AbstractExpresion* izquierda, AbstractExpresion* derecha);
AbstractExpresion* nuevoUnarioExpresion(AbstractExpresion* expresion);
/* bit a bit */
AbstractExpresion* nuevoBitAndExpresion(AbstractExpresion* izquierda, AbstractExpresion* derecha);
AbstractExpresion* nuevoShiftLeftExpresion(AbstractExpresion* izquierda, AbstractExpresion* derecha);
AbstractExpresion* nuevoBitOrExpresion(AbstractExpresion* izquierda, AbstractExpresion* derecha);
AbstractExpresion* nuevoBitXorExpresion(AbstractExpresion* izquierda, AbstractExpresion* derecha);
AbstractExpresion* nuevoShiftRightExpresion(AbstractExpresion* izquierda, AbstractExpresion* derecha);
AbstractExpresion* nuevoComparacionExpresion(AbstractExpresion* izquierda, AbstractExpresion* derecha);
AbstractExpresion* nuevoDesigualdadExpresion(AbstractExpresion* izquierda, AbstractExpresion* derecha);
/* Relacionales */
AbstractExpresion* nuevoMenorExpresion(AbstractExpresion* izquierda, AbstractExpresion* derecha);
AbstractExpresion* nuevoMayorExpresion(AbstractExpresion* izquierda, AbstractExpresion* derecha);
AbstractExpresion* nuevoMenorIgualExpresion(AbstractExpresion* izquierda, AbstractExpresion* derecha);
AbstractExpresion* nuevoMayorIgualExpresion(AbstractExpresion* izquierda, AbstractExpresion* derecha);
/* Lógicas */
AbstractExpresion* nuevoAndExpresion(AbstractExpresion* izquierda, AbstractExpresion* derecha);
AbstractExpresion* nuevoOrExpresion(AbstractExpresion* izquierda, AbstractExpresion* derecha);
AbstractExpresion* nuevoNotExpresion(AbstractExpresion* expresion);

/* cast */
AbstractExpresion* nuevoCastExpresion(TipoDato destino, AbstractExpresion* expr);
/* Builds String.valueOf */
AbstractExpresion* nuevoStringValueOfExpresion(AbstractExpresion* expr);
/* Builds parseos */
AbstractExpresion* nuevoParseIntExpresion(AbstractExpresion* expr);
AbstractExpresion* nuevoParseDoubleExpresion(AbstractExpresion* expr);
AbstractExpresion* nuevoParseFloatExpresion(AbstractExpresion* expr);
AbstractExpresion* nuevoStringEqualsExpresion(AbstractExpresion* izquierda, AbstractExpresion* derecha);
/* Builds mod arrays */
AbstractExpresion* nuevoStringJoinVariadic(AbstractExpresion* delimExpr, AbstractExpresion* listaArgs);
AbstractExpresion* nuevoArraysIndexOfExpresion(AbstractExpresion* arrayExpr, AbstractExpresion* keyExpr);
AbstractExpresion* nuevoArrayLengthExpresion(AbstractExpresion* arrayExpr);
AbstractExpresion* nuevoArrayAddExpresion(AbstractExpresion* arrayExpr, AbstractExpresion* elemExpr);

/*
    Builds if
*/
AbstractExpresion* nuevoIfExpresion(AbstractExpresion* expresion, AbstractExpresion* bloqueTrue);
AbstractExpresion* nuevoIfElseExpresion(AbstractExpresion* expresion, AbstractExpresion* bloqueTrue, AbstractExpresion* bloqueFalse);
AbstractExpresion* nuevoElseIfExpresion(AbstractExpresion* expresion, AbstractExpresion* bloqueTrue, AbstractExpresion* IfExpresionSiguiente);

/*
    Builds funciones, llamadas, restunr y bloques
*/
AbstractExpresion* nuevoFuncionExpresion(TipoDato tipoDato, char* nombre, AbstractExpresion* listaExpr, AbstractExpresion* bloque);
AbstractExpresion* nuevoLlamadaExpresion(char* id, AbstractExpresion* listaExpresiones);
AbstractExpresion* nuevoListaParametros();
AbstractExpresion* nuevoReturnExpresion(AbstractExpresion* expresion);
AbstractExpresion* nuevoBloqueExpresion(AbstractExpresion* listaSentencias);
/* break; */
AbstractExpresion* nuevoBreakExpresion(void);
/* continue; */
AbstractExpresion* nuevoContinueExpresion(void);
/* while */
AbstractExpresion* nuevoWhileExpresion(AbstractExpresion* condicion, AbstractExpresion* cuerpo);
/* for */
AbstractExpresion* nuevoForExpresion(AbstractExpresion* init, AbstractExpresion* cond, AbstractExpresion* update, AbstractExpresion* cuerpo);
/* foreach arrays*/
AbstractExpresion* nuevoForeachExpresion(AbstractExpresion* declVar, AbstractExpresion* coleccionExpr, AbstractExpresion* cuerpo);
/* switch-case */
AbstractExpresion* nuevoSwitchExpresion(AbstractExpresion* expr, AbstractExpresion* listaCasos, AbstractExpresion* bloqueDefault);
AbstractExpresion* nuevoListaCasos(void);
AbstractExpresion* nuevoCaseExpresion(AbstractExpresion* valor, AbstractExpresion* bloque);

/* Arrays*/
AbstractExpresion* nuevoArrayNewDeclaracion(TipoDato baseTipo, char* id, TipoDato newTipo, AbstractExpresion* sizeExpr);
AbstractExpresion* nuevoArrayAccessExpresion(char* id, AbstractExpresion* indexExpr);
AbstractExpresion* nuevoArrayElemAsignacion(char* id, AbstractExpresion* indexExpr, AbstractExpresion* valueExpr);
AbstractExpresion* nuevoArrayLiteralExpresion(AbstractExpresion* listaElementos);
AbstractExpresion* nuevoArrayLiteralVacioExpresion(void);
AbstractExpresion* nuevoMatrixNewDeclaracion(TipoDato baseTipo, char* id, TipoDato newTipo, AbstractExpresion* filasExpr, AbstractExpresion* colsExpr);
AbstractExpresion* nuevoMatrixAccessExpresion(char* id, AbstractExpresion* filaExpr, AbstractExpresion* colExpr);
AbstractExpresion* nuevoMatrixElemAsignacion(char* id, AbstractExpresion* filaExpr, AbstractExpresion* colExpr, AbstractExpresion* valueExpr);
AbstractExpresion* nuevoMultiArrayAccessExpresion(char* id, AbstractExpresion* indicesLista);
AbstractExpresion* nuevoMultiArrayElemAsignacion(char* id, AbstractExpresion* indicesLista, AbstractExpresion* valueExpr);
AbstractExpresion* nuevoMultiArrayNewDeclaracion(TipoDato baseTipo, char* id, TipoDato newTipo, AbstractExpresion* dimsLista);
AbstractExpresion* nuevoMultiArrayNewExpr(TipoDato baseTipo, AbstractExpresion* dimsLista);
AbstractExpresion* nuevoMultiArrayDeclSinInit(TipoDato baseTipo, char* id, int numDims);

#endif