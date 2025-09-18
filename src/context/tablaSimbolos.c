#include "tablaSimbolos.h"
#include "result.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

typedef struct {
    char* id;
    Clase clase;
    TipoDato tipo;     
    int numDims;       
    TipoDato tipoElemento; 
    char* dims;         
    char* ambito;
    int linea;
    int columna;
} SimRec;

static SimRec* RECS = NULL;
static size_t RECS_LEN = 0, RECS_CAP = 0;

void resetRegistroSimbolos(void) {
    for (size_t i = 0; i < RECS_LEN; ++i) {
        free(RECS[i].id);
        free(RECS[i].ambito);
    if(RECS[i].dims) free(RECS[i].dims);
    }
    RECS_LEN = 0;
}

static const char* claseStr(Clase c){
    switch(c){
        case VARIABLE: return "variable";
        case FUNCION:  return "funcion";
        case STRUCT:   return "struct";
        case CONSTANT: return "constante";
        default:       return "?";
    }
}

void registrarSimbolo(const char* id, Clase clase, TipoDato tipo, int numDims,
                      const char* ambito, int linea, int columna) {
    if (!id) id = "";
    if (!ambito) ambito = "";
    for (size_t i = 0; i < RECS_LEN; ++i) {
        if (RECS[i].clase == clase && RECS[i].linea == linea && RECS[i].columna == columna
            && strcmp(RECS[i].id, id) == 0
            && ((RECS[i].ambito && ambito && strcmp(RECS[i].ambito, ambito) == 0) || (!RECS[i].ambito && !ambito))) {
            return;
        }
    }
    if (RECS_LEN + 1 > RECS_CAP) {
        size_t nc = RECS_CAP ? RECS_CAP * 2 : 128;
        SimRec* nr = (SimRec*)realloc(RECS, nc * sizeof(SimRec));
        if (!nr) return;
        RECS = nr; RECS_CAP = nc;
    }
    SimRec* r = &RECS[RECS_LEN];
    r->id = strdup(id);
    r->clase = clase;
    r->tipo = tipo;
    r->numDims = numDims;
    r->tipoElemento = NULO;
    if(tipo == ARRAY && numDims > 0){
        size_t cap = (size_t)numDims * 2 + 1;
        r->dims = (char*)malloc(cap);
        if(r->dims){
            r->dims[0]='\0';
            for(int i=0;i<numDims;i++) strcat(r->dims, "[]");
        }
    } else {
        r->dims = NULL;
    }
    r->ambito = strdup(ambito);
    r->linea = linea;
    r->columna = columna;
    RECS_LEN++;
}

void actualizarSimboloArray(const char* id, TipoDato tipoElemento, const int* shape, int numDims){
    if(!id) return;
    for(size_t i=0;i<RECS_LEN;i++){
        SimRec* r = &RECS[i];
        if(strcmp(r->id, id)==0){
            if(r->tipo != ARRAY) return;
            r->tipoElemento = tipoElemento;
            if(r->dims) { free(r->dims); r->dims=NULL; }
            if(shape && numDims>0){
                char buf[512]; buf[0]='\0';
                for(int d=0; d<numDims; d++){
                    char tmp[32]; snprintf(tmp,sizeof(tmp), "[%d]", shape[d]);
                    if(strlen(buf)+strlen(tmp) < sizeof(buf)-1) strcat(buf,tmp);
                }
                r->dims = strdup(buf);
            } else if(numDims>0){
                size_t cap = (size_t)numDims * 2 + 1; r->dims=(char*)malloc(cap); if(r->dims){ r->dims[0]='\0'; for(int i=0;i<numDims;i++) strcat(r->dims, "[]"); }
            }
            return;
        }
    }
}

char* dumpRegistroSimbolosCSV(void) {
    size_t cap = 256;
    for (size_t i = 0; i < RECS_LEN; ++i) {
        cap += strlen(RECS[i].id) + strlen(RECS[i].ambito) + 64;
    }
    char* out = (char*)malloc(cap);
    if (!out) return NULL;
    size_t off = 0;
    off += snprintf(out+off, cap-off, "ID,Tipo Simbolo,Tipo Dato,Tipo Elemento,Dimensiones,Ambito,Linea,Columna\n");
    for (size_t i = 0; i < RECS_LEN; ++i) {
    const char* tipoStr = labelTipoDato[RECS[i].tipo];
    if (RECS[i].tipo == ARRAY) {
        if (RECS[i].numDims == 2) {
            tipoStr = "matriz"; 
        } else if (RECS[i].numDims == 1) {
            tipoStr = "vector";
        } else if (RECS[i].numDims > 2) {
            tipoStr = "array";
        }
    }
    const char* elemStr = RECS[i].tipoElemento!=NULO? labelTipoDato[RECS[i].tipoElemento] : "";
    const char* dimsStr = RECS[i].dims? RECS[i].dims : "";
    off += snprintf(out+off, cap-off, "%s,%s,%s,%s,%s,%s,%d,%d\n",
            RECS[i].id,
            claseStr(RECS[i].clase),
            tipoStr,
            elemStr,
            dimsStr,
            RECS[i].ambito,
            RECS[i].linea,
            RECS[i].columna);
    }
    out[off] = '\0';
    return out;
}
 
static size_t mx(size_t a, size_t b){ return a>b?a:b; }

char* dumpRegistroSimbolosAligned(void) {
    const char* hId = "ID";
    const char* hClase = "Tipo Simbolo";
    const char* hTipo = "Tipo Dato";
    const char* hElem = "Tipo Elemento";
    const char* hDims = "Dimensiones";
    const char* hAmb = "Ambito";
    const char* hLin = "Linea";
    const char* hCol = "Columna";

    size_t wId=strlen(hId), wClase=strlen(hClase), wTipo=strlen(hTipo), wElem=strlen(hElem), wDims=strlen(hDims), wAmb=strlen(hAmb), wLin=strlen(hLin), wCol=strlen(hCol);
    for (size_t i = 0; i < RECS_LEN; ++i) {
        const char* tipoStr = labelTipoDato[RECS[i].tipo];
        if (RECS[i].tipo == ARRAY) {
            if (RECS[i].numDims == 2) tipoStr = "matriz";
            else if (RECS_LEN && RECS[i].numDims == 1) tipoStr = "vector";
            else if (RECS[i].numDims > 2) tipoStr = "array";
        }
        const char* elemStr = RECS[i].tipoElemento!=NULO? labelTipoDato[RECS[i].tipoElemento] : "";
        const char* dimsStr = RECS[i].dims? RECS[i].dims : "";
        char bl[16], bc[16]; snprintf(bl,sizeof(bl), "%d", RECS[i].linea); snprintf(bc,sizeof(bc), "%d", RECS[i].columna);
        wId = mx(wId, strlen(RECS[i].id));
        wClase = mx(wClase, strlen(claseStr(RECS[i].clase)));
        wTipo = mx(wTipo, strlen(tipoStr));
        wElem = mx(wElem, strlen(elemStr));
        wDims = mx(wDims, strlen(dimsStr));
        wAmb = mx(wAmb, strlen(RECS[i].ambito));
        wLin = mx(wLin, strlen(bl));
        wCol = mx(wCol, strlen(bc));
    }
    size_t wSum = wId + wClase + wTipo + wElem + wDims + wAmb + wLin + wCol;
    size_t perLine = wSum + (2 * 7) + 1; 
    size_t cap = (RECS_LEN + 2) * (perLine + 1) + 1; 
    char* out = (char*)malloc(cap);
    if(!out) return NULL;
    size_t off=0;

    off += snprintf(out+off, cap-off, "%-*.*s  %-*.*s  %-*.*s  %-*.*s  %-*.*s  %-*.*s  %-*.*s  %-*.*s\n",
                    (int)wId,(int)wId,hId,
                    (int)wClase,(int)wClase,hClase,
                    (int)wTipo,(int)wTipo,hTipo,
                    (int)wElem,(int)wElem,hElem,
                    (int)wDims,(int)wDims,hDims,
                    (int)wAmb,(int)wAmb,hAmb,
                    (int)wLin,(int)wLin,hLin,
                    (int)wCol,(int)wCol,hCol);
    off += snprintf(out+off, cap-off, "%.*s  %.*s  %.*s  %.*s  %.*s  %.*s  %.*s  %.*s\n",
                    (int)wId,  "----------------------------------------",
                    (int)wClase,"----------------------------------------",
                    (int)wTipo, "----------------------------------------",
                    (int)wElem, "----------------------------------------",
                    (int)wDims, "----------------------------------------",
                    (int)wAmb,  "----------------------------------------",
                    (int)wLin,  "----------------------------------------",
                    (int)wCol,  "----------------------------------------");

    for (size_t i = 0; i < RECS_LEN; ++i) {
        const char* tipoStr = labelTipoDato[RECS[i].tipo];
        if (RECS[i].tipo == ARRAY) {
            if (RECS[i].numDims == 2) tipoStr = "matriz";
            else if (RECS[i].numDims == 1) tipoStr = "vector";
            else if (RECS[i].numDims > 2) tipoStr = "array";
        }
        const char* elemStr = RECS[i].tipoElemento!=NULO? labelTipoDato[RECS[i].tipoElemento] : "";
        const char* dimsStr = RECS[i].dims? RECS[i].dims : "";
        char bl[16], bc[16]; snprintf(bl,sizeof(bl), "%d", RECS[i].linea); snprintf(bc,sizeof(bc), "%d", RECS[i].columna);
    off += snprintf(out+off, cap-off, "%-*.*s  %-*.*s  %-*.*s  %-*.*s  %-*.*s  %-*.*s  %-*.*s  %-*.*s\n",
            (int)wId,(int)wId, RECS[i].id,
            (int)wClase,(int)wClase, claseStr(RECS[i].clase),
            (int)wTipo,(int)wTipo, tipoStr,
            (int)wElem,(int)wElem, elemStr,
            (int)wDims,(int)wDims, dimsStr,
            (int)wAmb,(int)wAmb, RECS[i].ambito,
            (int)wLin,(int)wLin, bl,
            (int)wCol,(int)wCol, bc);
    }
    out[off]='\0';
    return out;
}
