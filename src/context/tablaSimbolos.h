#ifndef TABLA_SIMBOLOS_H
#define TABLA_SIMBOLOS_H

#include "context.h"
void resetRegistroSimbolos(void);
void registrarSimbolo(const char* id, Clase clase, TipoDato tipo, int numDims,
                      const char* ambito, int linea, int columna);
void actualizarSimboloArray(const char* id, TipoDato tipoElemento, const int* shape, int numDims);
char* dumpRegistroSimbolosCSV(void);

char* dumpRegistroSimbolosAligned(void);

#endif
