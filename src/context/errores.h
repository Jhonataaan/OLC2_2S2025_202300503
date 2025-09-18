#ifndef ERRORES_H
#define ERRORES_H

#include <stddef.h>


void resetRegistroErrores(void);

void registrarError(const char* tipo, const char* descripcion,
                    const char* ambito, int linea, int columna);

char* dumpRegistroErroresCSV(void);

char* dumpRegistroErroresAligned(void);

#endif
