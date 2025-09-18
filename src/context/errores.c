#include "errores.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

typedef struct {
    char* tipo;       /* "Léxico", "Sintáctico", "Semántico" */
    char* descripcion;
    char* ambito;     /* puede ser NULL/"Global" si no aplica */
    int linea;
    int columna;
} ErrRec;

static ErrRec* ERRS = NULL;
static size_t ERRS_LEN = 0, ERRS_CAP = 0;

void resetRegistroErrores(void) {
    for (size_t i = 0; i < ERRS_LEN; ++i) {
        free(ERRS[i].tipo);
        free(ERRS[i].descripcion);
        free(ERRS[i].ambito);
    }
    ERRS_LEN = 0;
}

void registrarError(const char* tipo, const char* descripcion,
                    const char* ambito, int linea, int columna) {
    if (!tipo) tipo = "Semántico";
    if (!descripcion) descripcion = "";
    if (!ambito) ambito = "Global";
    if (ERRS_LEN + 1 > ERRS_CAP) {
        size_t nc = ERRS_CAP ? ERRS_CAP * 2 : 64;
        ErrRec* nr = (ErrRec*)realloc(ERRS, nc * sizeof(ErrRec));
        if (!nr) return;
        ERRS = nr; ERRS_CAP = nc;
    }
    ERRS[ERRS_LEN].tipo = strdup(tipo);
    ERRS[ERRS_LEN].descripcion = strdup(descripcion);
    ERRS[ERRS_LEN].ambito = strdup(ambito);
    ERRS[ERRS_LEN].linea = linea;
    ERRS[ERRS_LEN].columna = columna;
    ERRS_LEN++;
}

char* dumpRegistroErroresCSV(void) {
    size_t cap = 256;
    for (size_t i = 0; i < ERRS_LEN; ++i) {
        cap += (ERRS[i].tipo ? strlen(ERRS[i].tipo) : 0)
             + (ERRS[i].descripcion ? strlen(ERRS[i].descripcion) : 0)
             + (ERRS[i].ambito ? strlen(ERRS[i].ambito) : 0) + 64;
    }
    char* out = (char*)malloc(cap);
    if (!out) return NULL;
    size_t off = 0;
    off += snprintf(out+off, cap-off, "No.,Tipo,Descripcion,Ambito,Linea,Columna\n");
    for (size_t i = 0; i < ERRS_LEN; ++i) {
        off += snprintf(out+off, cap-off, "%zu,%s,%s,%s,%d,%d\n",
                        i+1,
                        ERRS[i].tipo ? ERRS[i].tipo : "",
                        ERRS[i].descripcion ? ERRS[i].descripcion : "",
                        ERRS[i].ambito ? ERRS[i].ambito : "",
                        ERRS[i].linea,
                        ERRS[i].columna);
    }
    out[off] = '\0';
    return out;
}

static size_t maxs(size_t a, size_t b){ return a>b?a:b; }

char* dumpRegistroErroresAligned(void) {
    const char* hNo = "No.";
    const char* hTipo = "Tipo";
    const char* hAmbito = "Ambito";
    const char* hLinea = "Linea";
    const char* hCol = "Columna";
    const char* hDesc = "Descripcion";

    size_t wNo = strlen(hNo);
    size_t wTipo = strlen(hTipo);
    size_t wAmb = strlen(hAmbito);
    size_t wLin = strlen(hLinea);
    size_t wCol = strlen(hCol);

    for (size_t i = 0; i < ERRS_LEN; ++i) {
        char b[32];
        snprintf(b, sizeof(b), "%zu", i+1); wNo = maxs(wNo, strlen(b));
        wTipo = maxs(wTipo, ERRS[i].tipo ? strlen(ERRS[i].tipo) : 0);
        wAmb = maxs(wAmb, ERRS[i].ambito ? strlen(ERRS[i].ambito) : 0);
        snprintf(b, sizeof(b), "%d", ERRS[i].linea); wLin = maxs(wLin, strlen(b));
        snprintf(b, sizeof(b), "%d", ERRS[i].columna); wCol = maxs(wCol, strlen(b));
    }

    size_t wSum = wNo + wTipo + wAmb + wLin + wCol;
    size_t perHeader = wSum + (2*5) - 2 + 1; 
    size_t perRowFixed = wSum + (2*5) - 2 + 1; 
    size_t cap = perHeader * 2 + perRowFixed * (ERRS_LEN?ERRS_LEN:1); 
    for (size_t i = 0; i < ERRS_LEN; ++i) cap += (ERRS[i].descripcion?strlen(ERRS[i].descripcion):0) + 1;
    char* out = (char*)malloc(cap);
    if (!out) return NULL;
    size_t off = 0;

    off += snprintf(out+off, cap-off, "%-*.*s  %-*.*s  %-*.*s  %-*.*s  %-*.*s  %s\n",
                    (int)wNo,(int)wNo, hNo,
                    (int)wTipo,(int)wTipo, hTipo,
                    (int)wAmb,(int)wAmb, hAmbito,
                    (int)wLin,(int)wLin, hLinea,
                    (int)wCol,(int)wCol, hCol, hDesc);

    off += snprintf(out+off, cap-off, "%.*s  %.*s  %.*s  %.*s  %.*s  %.*s\n",
                    (int)wNo, "----------------------------------------",
                    (int)wTipo, "----------------------------------------",
                    (int)wAmb, "----------------------------------------",
                    (int)wLin, "----------------------------------------",
                    (int)wCol, "----------------------------------------",
                    10, "----------");

    for (size_t i = 0; i < ERRS_LEN; ++i) {
        char bno[32], bl[32], bc[32];
        snprintf(bno, sizeof(bno), "%zu", i+1);
        snprintf(bl, sizeof(bl), "%d", ERRS[i].linea);
        snprintf(bc, sizeof(bc), "%d", ERRS[i].columna);
    off += snprintf(out+off, cap-off, "%-*.*s  %-*.*s  %-*.*s  %-*.*s  %-*.*s  %s\n",
            (int)wNo,(int)wNo, bno,
            (int)wTipo,(int)wTipo, ERRS[i].tipo?ERRS[i].tipo:"",
            (int)wAmb,(int)wAmb, ERRS[i].ambito?ERRS[i].ambito:"",
            (int)wLin,(int)wLin, bl,
            (int)wCol,(int)wCol, bc,
            ERRS[i].descripcion?ERRS[i].descripcion:"");
    }
    out[off] = '\0';
    return out;
}
