%{
    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include "ast/AbstractExpresion.h"
    #include "context/errores.h"

    /* Prototipo del scanner */
    extern int yylex(void);
    extern AbstractExpresion* ast_root;
    /* yyerror con firma estándar */
    void yyerror(const char *s);
%}

/* Esto va al parser.tab.h */
%code requires {
    #include "ast/nodos/builders.h"
    #include "context/result.h"
    #include "ast/nodos/instrucciones/instruccion/funcion.h"
}

/* Seguimiento de ubicaciones */
%locations
/* Mensajes de error detallados */
//%define parse.error verbose

/* Unión de tipos semánticos */
%union {
    char* string;
    AbstractExpresion* nodo;
    TipoDato tipoDato;
    int entero; /* para contar corchetes vacíos */
}

/* Tokens tipados */
%token <string> TOKEN_PRINT TOKEN_DINT TOKEN_DFLOAT TOKEN_IF TOKEN_ELSE TOKEN_TRUE TOKEN_FALSE TOKEN_DVOID
TOKEN_DSTRING TOKEN_UNSIGNED_INTEGER TOKEN_REAL TOKEN_STRING TOKEN_IDENTIFIER TOKEN_RETURN
TOKEN_NULL TOKEN_DCHAR TOKEN_CHAR TOKEN_DDOUBLE TOKEN_DBOOLEAN TOKEN_FINAL
TOKEN_SWITCH TOKEN_CASE TOKEN_DEFAULT TOKEN_BREAK TOKEN_WHILE TOKEN_FOR
TOKEN_CONTINUE
TOKEN_NEW
TOKEN_PUBLIC TOKEN_STATIC
TOKEN_STRINGVALUEOF
TOKEN_STRINGJOIN TOKEN_ARRAYS_INDEXOF
TOKEN_INTEGER_PARSEINT TOKEN_DOUBLE_PARSEDOUBLE TOKEN_FLOAT_PARSEFLOAT

TOKEN_MASEQUAL TOKEN_MENOSEQUAL TOKEN_MULEQUAL TOKEN_DIVEQUAL TOKEN_MODEQUAL
TOKEN_ANDEQUAL TOKEN_OREQUAL TOKEN_XOREQUAL TOKEN_SHLEFTEQUAL TOKEN_SHRIGHTEQUAL

TOKEN_INC TOKEN_DEC
%token <string> TOKEN_REALF
%token TOKEN_SHIZQ TOKEN_SHDER
%token TOKEN_EQUALS TOKEN_NEQUAL TOKEN_LESSEQUAL TOKEN_GREATEREQUAL
%token TOKEN_LAND TOKEN_LOR
%token TOKEN_LENGTH TOKEN_ADD

%type <nodo> s lSentencia sentencia expr imprimir lista_Expr bloque decl_o_funcion declaracion_var primitivo sentencia_if sentencia_while sentencia_for sentencia_foreach lista_params param
%type <nodo> indices_list dims_list
%type <nodo> for_init for_cond for_update
%type <nodo> sentencia_switch lista_casos caso opt_default
%type <nodo> opt_pyc
%type <nodo> foreach_param
%type <tipoDato> tipoPrimitivo tipoRetorno
%type <entero> dims_empty_1plus

%right '=' TOKEN_MASEQUAL TOKEN_MENOSEQUAL TOKEN_MULEQUAL TOKEN_DIVEQUAL TOKEN_MODEQUAL TOKEN_ANDEQUAL TOKEN_OREQUAL TOKEN_XOREQUAL TOKEN_SHLEFTEQUAL TOKEN_SHRIGHTEQUAL
%left '|'    
%left '^'    
%left '&'    
%left TOKEN_LOR
%left TOKEN_LAND
%left TOKEN_SHIZQ TOKEN_SHDER
%left '<' '>' TOKEN_LESSEQUAL TOKEN_GREATEREQUAL
%left TOKEN_EQUALS TOKEN_NEQUAL
%left '+' '-'
%left '*' '/' '%'
%right '!' NEG
%left '.'

%%

%start s;

s: lSentencia  { ast_root = $1; $$ = $1; }
    ;

lSentencia: lSentencia sentencia opt_pyc { agregarHijo($1, $2); $$ = $1;}
    | sentencia opt_pyc {
                        AbstractExpresion* b = nuevoInstruccionesExpresion();
                        agregarHijo(b, $1);
                        $$ =  b;
                    }
    
    | lSentencia error ';' { yyerrok; $$ = $1; }
    | error ';' {
                        AbstractExpresion* b = nuevoInstruccionesExpresion();
                        $$ =  b; yyerrok;
                 }
    ;

sentencia: imprimir {$$ = $1; }
    | bloque {$$ = $1;}
    | decl_o_funcion {$$ = $1;}  /* Nueva regla unificada */
    | TOKEN_BREAK { $$ = nuevoBreakExpresion(); }
    | TOKEN_CONTINUE { $$ = nuevoContinueExpresion(); }
    | sentencia_switch { $$ = $1; }
    | sentencia_while { $$ = $1; }
    | sentencia_for { $$ = $1; }
    | sentencia_foreach { $$ = $1; }
    | TOKEN_IDENTIFIER '(' lista_Expr ')' { $$ = nuevoLlamadaExpresion($1, $3); }
    | TOKEN_IDENTIFIER '(' ')' { $$ = nuevoLlamadaExpresion($1, NULL); }
    | TOKEN_IDENTIFIER '=' expr { $$ = nuevoAsignacionExpresion($1, $3); }
    | TOKEN_IDENTIFIER indices_list '=' expr { $$ = nuevoMultiArrayElemAsignacion($1, $2, $4); }
    | TOKEN_IDENTIFIER TOKEN_MASEQUAL expr { $$ = nuevoAsignacionExpresion($1, nuevoSumaExpresion(nuevoIdentificadorExpresion(strdup($1)), $3)); }
    | TOKEN_IDENTIFIER TOKEN_MENOSEQUAL expr { $$ = nuevoAsignacionExpresion($1, nuevoRestaExpresion(nuevoIdentificadorExpresion(strdup($1)), $3)); }
    | TOKEN_IDENTIFIER TOKEN_MULEQUAL expr { $$ = nuevoAsignacionExpresion($1, nuevoMultiplicacionExpresion(nuevoIdentificadorExpresion(strdup($1)), $3)); }
    | TOKEN_IDENTIFIER TOKEN_DIVEQUAL expr { $$ = nuevoAsignacionExpresion($1, nuevoDivisionExpresion(nuevoIdentificadorExpresion(strdup($1)), $3)); }
    | TOKEN_IDENTIFIER TOKEN_MODEQUAL expr { $$ = nuevoAsignacionExpresion($1, nuevoModuloExpresion(nuevoIdentificadorExpresion(strdup($1)), $3)); }
    | TOKEN_IDENTIFIER TOKEN_ANDEQUAL expr { $$ = nuevoAsignacionExpresion($1, nuevoBitAndExpresion(nuevoIdentificadorExpresion(strdup($1)), $3)); }
    | TOKEN_IDENTIFIER TOKEN_OREQUAL expr { $$ = nuevoAsignacionExpresion($1, nuevoBitOrExpresion(nuevoIdentificadorExpresion(strdup($1)), $3)); }
    | TOKEN_IDENTIFIER TOKEN_XOREQUAL expr { $$ = nuevoAsignacionExpresion($1, nuevoBitXorExpresion(nuevoIdentificadorExpresion(strdup($1)), $3)); }
    | TOKEN_IDENTIFIER TOKEN_SHLEFTEQUAL expr { $$ = nuevoAsignacionExpresion($1, nuevoShiftLeftExpresion(nuevoIdentificadorExpresion(strdup($1)), $3)); }
    | TOKEN_IDENTIFIER TOKEN_SHRIGHTEQUAL expr { $$ = nuevoAsignacionExpresion($1, nuevoShiftRightExpresion(nuevoIdentificadorExpresion(strdup($1)), $3)); }
    | TOKEN_IDENTIFIER TOKEN_INC { $$ = nuevoAsignacionExpresion($1, nuevoSumaExpresion(nuevoIdentificadorExpresion(strdup($1)), nuevoPrimitivoExpresion(strdup("1"), INT))); }
    | TOKEN_IDENTIFIER TOKEN_DEC { $$ = nuevoAsignacionExpresion($1, nuevoRestaExpresion(nuevoIdentificadorExpresion(strdup($1)), nuevoPrimitivoExpresion(strdup("1"), INT))); }
    | TOKEN_INC TOKEN_IDENTIFIER { $$ = nuevoAsignacionExpresion($2, nuevoSumaExpresion(nuevoIdentificadorExpresion(strdup($2)), nuevoPrimitivoExpresion(strdup("1"), INT))); }
    | TOKEN_DEC TOKEN_IDENTIFIER { $$ = nuevoAsignacionExpresion($2, nuevoRestaExpresion(nuevoIdentificadorExpresion(strdup($2)), nuevoPrimitivoExpresion(strdup("1"), INT))); }
    | sentencia_if { $$ = $1; }
    | TOKEN_RETURN { $$ = NULL; }
    | TOKEN_RETURN expr { $$ = nuevoReturnExpresion($2); } 
    | error ';' { $$ = nuevoPrimitivoExpresion(NULL, NULO); yyerrok; }
    ;

decl_o_funcion: tipoPrimitivo TOKEN_IDENTIFIER { $$ = nuevoDeclaracionVariables($1, $2, NULL); }
    | tipoPrimitivo TOKEN_IDENTIFIER '=' expr { $$ = nuevoDeclaracionVariables($1, $2, $4); }
    | TOKEN_FINAL tipoPrimitivo TOKEN_IDENTIFIER '=' expr { $$ = nuevoDeclaracionConstante($2, $3, $5); }

    | tipoPrimitivo TOKEN_IDENTIFIER '(' lista_params ')' bloque { 
        $$ = nuevoFuncionExpresion($1, $2, $4, $6); 
    }
    | tipoPrimitivo TOKEN_IDENTIFIER '(' ')' bloque { $$ = nuevoFuncionExpresion($1, $2, NULL, $5); }

    | TOKEN_DVOID TOKEN_IDENTIFIER '(' lista_params ')' bloque { $$ = nuevoFuncionExpresion(VOID, $2, $4, $6); }
    | TOKEN_DVOID TOKEN_IDENTIFIER '(' ')' bloque { $$ = nuevoFuncionExpresion(VOID, $2, NULL, $5); }

    | TOKEN_PUBLIC TOKEN_STATIC TOKEN_DVOID TOKEN_IDENTIFIER '(' ')' bloque {
        AbstractExpresion* f = nuevoFuncionExpresion(VOID, $4, NULL, $7);
        FuncionExpresion* fn = (FuncionExpresion*)f; fn->esPublic=1; fn->esStatic=1; $$ = f;
    }

    | tipoPrimitivo '[' ']' TOKEN_IDENTIFIER '=' TOKEN_NEW tipoPrimitivo '[' expr ']' {
        $$ = nuevoArrayNewDeclaracion($1, $4, $7, $9);
    }
    | tipoPrimitivo TOKEN_IDENTIFIER '[' ']' '=' TOKEN_NEW tipoPrimitivo '[' expr ']' {
        $$ = nuevoArrayNewDeclaracion($1, $2, $7, $9);
    }
    | tipoPrimitivo '[' ']' TOKEN_IDENTIFIER '=' '{' lista_Expr '}' {
        $$ = nuevoDeclaracionVariables($1, $4, nuevoArrayLiteralExpresion($7));
    }
    | tipoPrimitivo TOKEN_IDENTIFIER '[' ']' '=' '{' lista_Expr '}' {
        $$ = nuevoDeclaracionVariables($1, $2, nuevoArrayLiteralExpresion($7));
    }

    | tipoPrimitivo '[' ']' TOKEN_IDENTIFIER '=' expr {
        $$ = nuevoDeclaracionVariables($1, $4, $6);
    }
    | tipoPrimitivo TOKEN_IDENTIFIER '[' ']' '=' expr {
        $$ = nuevoDeclaracionVariables($1, $2, $6);
    }

    | tipoPrimitivo dims_empty_1plus TOKEN_IDENTIFIER { 
        $$ = nuevoMultiArrayDeclSinInit($1, $3, $2); 
    }
    | tipoPrimitivo dims_empty_1plus TOKEN_IDENTIFIER '=' TOKEN_NEW tipoPrimitivo dims_list { 
        $$ = nuevoMultiArrayNewDeclaracion($1, $3, $6, $7); 
    }
    | tipoPrimitivo TOKEN_IDENTIFIER dims_empty_1plus { 
        $$ = nuevoMultiArrayDeclSinInit($1, $2, $3); 
    }
    | tipoPrimitivo TOKEN_IDENTIFIER dims_empty_1plus '=' TOKEN_NEW tipoPrimitivo dims_list { 
        $$ = nuevoMultiArrayNewDeclaracion($1, $2, $6, $7); 
    }
    | tipoPrimitivo dims_empty_1plus TOKEN_IDENTIFIER '=' '{' lista_Expr '}' {
        $$ = nuevoDeclaracionVariables($1, $3, nuevoArrayLiteralExpresion($6));
    }
    | tipoPrimitivo TOKEN_IDENTIFIER dims_empty_1plus '=' '{' lista_Expr '}' {
        $$ = nuevoDeclaracionVariables($1, $2, nuevoArrayLiteralExpresion($6));
    }
    ;

sentencia_switch: TOKEN_SWITCH '(' expr ')' '{' lista_casos opt_default '}' { $$ = nuevoSwitchExpresion($3, $6, $7); }
    ;

lista_casos: lista_casos caso { agregarHijo($1, $2); $$ = $1; }
    | /* empty */ { $$ = nuevoListaCasos(); }
    ;

caso: TOKEN_CASE expr ':' bloque { $$ = nuevoCaseExpresion($2, $4); }
    | TOKEN_CASE expr ':' { $$ = nuevoCaseExpresion($2, NULL); }
    | TOKEN_CASE expr ':' lSentencia { $$ = nuevoCaseExpresion($2, nuevoBloqueExpresion($4)); }
    ;

opt_default: TOKEN_DEFAULT ':' bloque { $$ = $3; }
    | TOKEN_DEFAULT ':' lSentencia { $$ = nuevoBloqueExpresion($3); }
    | /* empty */ { $$ = NULL; }
    ;

opt_pyc: ';' { $$ = NULL; } | /* empty */ { $$ = NULL; };

lista_Expr: lista_Expr ','  expr { agregarHijo($1, $3); $$ = $1; }
    | expr { 
                AbstractExpresion* b = nuevoListaExpresiones();
                agregarHijo(b, $1);
                $$ =  b;
            }
    ;

imprimir: TOKEN_PRINT '(' lista_Expr ')' { $$ =  nuevoPrintExpresion($3); }
    | TOKEN_PRINT '(' ')' { 
            AbstractExpresion* vacia = nuevoListaExpresiones();
            $$ = nuevoPrintExpresion(vacia);
        }
    ;

bloque: '{' lSentencia '}' { $$ =  nuevoBloqueExpresion($2); }
    | '{' error '}' { yyerrok; $$ = nuevoBloqueExpresion(nuevoInstruccionesExpresion()); }
    ;

declaracion_var: tipoPrimitivo TOKEN_IDENTIFIER { $$ = nuevoDeclaracionVariables($1, $2, NULL); }
    | tipoPrimitivo TOKEN_IDENTIFIER '=' expr { $$ = nuevoDeclaracionVariables($1, $2, $4); }
    | TOKEN_FINAL tipoPrimitivo TOKEN_IDENTIFIER '=' expr { $$ = nuevoDeclaracionConstante($2, $3, $5); }
    | tipoPrimitivo '[' ']' TOKEN_IDENTIFIER '=' TOKEN_NEW tipoPrimitivo '[' expr ']' {
            $$ = nuevoArrayNewDeclaracion($1, $4, $7, $9);
        }
    | tipoPrimitivo TOKEN_IDENTIFIER '[' ']' '=' TOKEN_NEW tipoPrimitivo '[' expr ']' {
            $$ = nuevoArrayNewDeclaracion($1, $2, $7, $9);
        }
    | tipoPrimitivo '[' ']' TOKEN_IDENTIFIER '=' '{' lista_Expr '}' { /* int[] id = { ... } */
            $$ = nuevoDeclaracionVariables($1, $4, nuevoArrayLiteralExpresion($7));
        }
    | tipoPrimitivo TOKEN_IDENTIFIER '[' ']' '=' '{' lista_Expr '}' { /* int id[] = { ... } */
            $$ = nuevoDeclaracionVariables($1, $2, nuevoArrayLiteralExpresion($7));
        }
    | tipoPrimitivo '[' ']' TOKEN_IDENTIFIER '=' expr { $$ = nuevoDeclaracionVariables($1, $4, $6); }
    | tipoPrimitivo TOKEN_IDENTIFIER '[' ']' '=' expr { $$ = nuevoDeclaracionVariables($1, $2, $6); }
    /* PARA ARRAYS DE 2 EN ADELANTE JEJE */
    | tipoPrimitivo dims_empty_1plus TOKEN_IDENTIFIER { $$ = nuevoMultiArrayDeclSinInit($1, $3, $2); }
    | tipoPrimitivo dims_empty_1plus TOKEN_IDENTIFIER '=' TOKEN_NEW tipoPrimitivo dims_list { $$ = nuevoMultiArrayNewDeclaracion($1, $3, $6, $7); }
    | tipoPrimitivo TOKEN_IDENTIFIER dims_empty_1plus { $$ = nuevoMultiArrayDeclSinInit($1, $2, $3); }
    | tipoPrimitivo TOKEN_IDENTIFIER dims_empty_1plus '=' TOKEN_NEW tipoPrimitivo dims_list { $$ = nuevoMultiArrayNewDeclaracion($1, $2, $6, $7); }
    | tipoPrimitivo dims_empty_1plus TOKEN_IDENTIFIER '=' '{' lista_Expr '}' { 
            $$ = nuevoDeclaracionVariables($1, $3, nuevoArrayLiteralExpresion($6));
        }
    | tipoPrimitivo TOKEN_IDENTIFIER dims_empty_1plus '=' '{' lista_Expr '}' { 
            $$ = nuevoDeclaracionVariables($1, $2, nuevoArrayLiteralExpresion($6));
        }
        ;

sentencia_if: TOKEN_IF '(' expr ')' bloque { $$ = nuevoIfExpresion($3, $5); }
    | TOKEN_IF '(' expr ')' bloque TOKEN_ELSE bloque { $$ = nuevoIfElseExpresion($3, $5, $7); }
    | TOKEN_IF '(' expr ')' bloque TOKEN_ELSE sentencia_if { $$ = nuevoElseIfExpresion($3, $5, $7); }
    ;

sentencia_while: TOKEN_WHILE '(' expr ')' bloque { $$ = nuevoWhileExpresion($3, $5); }
    ;

sentencia_for: TOKEN_FOR '(' for_init ';' for_cond ';' for_update ')' bloque { $$ = nuevoForExpresion($3, $5, $7, $9); }
    | TOKEN_FOR '(' for_init ';' for_cond ';' for_update ')' sentencia { AbstractExpresion* lst = nuevoInstruccionesExpresion(); agregarHijo(lst, $9); $$ = nuevoForExpresion($3, $5, $7, nuevoBloqueExpresion(lst)); }
    ;

sentencia_foreach: TOKEN_FOR '(' foreach_param ':' expr ')' bloque {
        $$ = nuevoForeachExpresion($3, $5, $7);
    }
    | TOKEN_FOR '(' foreach_param ':' expr ')' sentencia {
        AbstractExpresion* lst = nuevoInstruccionesExpresion(); 
        agregarHijo(lst, $7);
        $$ = nuevoForeachExpresion($3, $5, nuevoBloqueExpresion(lst));
    }
    ;

foreach_param: tipoPrimitivo TOKEN_IDENTIFIER { 
        $$ = nuevoDeclaracionVariables($1, $2, NULL); 
    }
    | tipoPrimitivo '[' ']' TOKEN_IDENTIFIER { 
        $$ = nuevoMultiArrayDeclSinInit($1, $4, 1); 
    }
    | tipoPrimitivo dims_empty_1plus TOKEN_IDENTIFIER { 
        $$ = nuevoMultiArrayDeclSinInit($1, $3, $2); 
    }
    ;
    
for_init: declaracion_var { $$ = $1; }
    | expr { $$ = $1; }
    | /* empty */ { $$ = NULL; }
    ;

for_cond: expr { $$ = $1; }
    | /* empty */ { $$ = NULL; }
    ;

for_update: expr { $$ = $1; }
    | /* empty */ { $$ = NULL; }
    ;

lista_params: lista_params ',' param { agregarHijo($1, $3); $$ = $1; }
    | param { AbstractExpresion* b = nuevoListaParametros(); agregarHijo(b, $1); $$ = b; }
    ;

param: tipoPrimitivo TOKEN_IDENTIFIER { $$ = nuevoDeclaracionVariables($1, $2, NULL); }
    /* Parámetro arreglo 1+ dimensiones: int[] a, int[][] a, ... */
    | tipoPrimitivo dims_empty_1plus TOKEN_IDENTIFIER { $$ = nuevoMultiArrayDeclSinInit($1, $3, $2); }
    ;

expr: expr '+' expr   { $$ =  nuevoSumaExpresion($1, $3);  }
    | expr '-' expr { $$ =  nuevoRestaExpresion($1, $3); }
    | expr '*' expr { $$ =  nuevoMultiplicacionExpresion($1, $3); }
    | expr '/' expr { $$ =  nuevoDivisionExpresion($1, $3); }
    | expr '%' expr { $$ =  nuevoModuloExpresion($1, $3); }
    | expr '&' expr { $$ =  nuevoBitAndExpresion($1, $3); }
    | expr '|' expr { $$ =  nuevoBitOrExpresion($1, $3); }
    | expr TOKEN_LAND expr { $$ = nuevoAndExpresion($1, $3); }
    | expr TOKEN_LOR expr  { $$ = nuevoOrExpresion($1, $3); }
    | expr '^' expr { $$ =  nuevoBitXorExpresion($1, $3); }
    | expr TOKEN_SHIZQ expr { $$ =  nuevoShiftLeftExpresion($1, $3); }
    | expr TOKEN_SHDER expr { $$ =  nuevoShiftRightExpresion($1, $3); }
    | expr '<' expr { $$ = nuevoMenorExpresion($1, $3); }
    | expr '>' expr { $$ = nuevoMayorExpresion($1, $3); }
    | expr TOKEN_LESSEQUAL expr { $$ = nuevoMenorIgualExpresion($1, $3); }
    | expr TOKEN_GREATEREQUAL expr { $$ = nuevoMayorIgualExpresion($1, $3); }
    | TOKEN_IDENTIFIER '.' TOKEN_LENGTH { $$ = nuevoArrayLengthExpresion(nuevoIdentificadorExpresion($1)); }
    | TOKEN_IDENTIFIER '.' TOKEN_ADD '(' expr ')' { $$ = nuevoArrayAddExpresion(nuevoIdentificadorExpresion($1), $5); }
    | expr '.' TOKEN_LENGTH { $$ = nuevoArrayLengthExpresion($1); }
    | expr '.' TOKEN_ADD '(' expr ')' { $$ = nuevoArrayAddExpresion($1, $5); }
    | TOKEN_DSTRING '.' TOKEN_IDENTIFIER '(' lista_Expr ')' {
            if (strcmp($1, "String") == 0 && strcmp($3, "valueOf") == 0) {
                if ($5->numHijos == 1) $$ = nuevoStringValueOfExpresion($5->hijos[0]);
                else { registrarError("Semántico", "String.valueOf requiere 1 argumento", "Global", yylloc.first_line, yylloc.first_column); $$ = nuevoPrimitivoExpresion(NULL, NULO); }
            } else if (strcmp($1, "String") == 0 && strcmp($3, "join") == 0) {
                if ($5->numHijos == 0) { registrarError("Semántico", "String.join requiere al menos delimitador", "Global", yylloc.first_line, yylloc.first_column); $$ = nuevoPrimitivoExpresion(NULL, NULO); }
                else { AbstractExpresion* delim = $5->hijos[0]; AbstractExpresion* argsList = nuevoListaExpresiones(); for (size_t i = 1; i < $5->numHijos; ++i) agregarHijo(argsList, $5->hijos[i]); $$ = nuevoStringJoinVariadic(delim, argsList); }
            } else {
                char msg[128]; snprintf(msg,sizeof(msg),"Método %s.%s no soportado", $1, $3); registrarError("Semántico", msg, "Global", yylloc.first_line, yylloc.first_column); $$ = nuevoPrimitivoExpresion(NULL, NULO);
            }
        }
    | TOKEN_STRINGVALUEOF '(' lista_Expr ')' {
            if ($3->numHijos != 1) {
                registrarError("Semántico", "String.valueOf requiere 1 argumento", "Global", yylloc.first_line, yylloc.first_column);
                $$ = nuevoPrimitivoExpresion(NULL, NULO);
            } else {
                $$ = nuevoStringValueOfExpresion($3->hijos[0]);
            }
        }
    | TOKEN_STRINGJOIN '(' lista_Expr ')' {
            if ($3->numHijos == 0) {
                registrarError("Semántico", "String.join requiere al menos delimitador", "Global", yylloc.first_line, yylloc.first_column);
                $$ = nuevoPrimitivoExpresion(NULL, NULO);
            } else {
                AbstractExpresion* delim = $3->hijos[0];
                AbstractExpresion* argsList = nuevoListaExpresiones();
                for(size_t i=1;i<$3->numHijos;++i) agregarHijo(argsList, $3->hijos[i]);
                $$ = nuevoStringJoinVariadic(delim, argsList);
            }
        }
    | TOKEN_INTEGER_PARSEINT '(' lista_Expr ')' {
            if ($3->numHijos != 1) {
                registrarError("Semántico", "Integer.parseInt requiere 1 argumento", "Global", yylloc.first_line, yylloc.first_column);
                $$ = nuevoPrimitivoExpresion(NULL, NULO);
            } else {
                $$ = nuevoParseIntExpresion($3->hijos[0]);
            }
        }
    | TOKEN_DOUBLE_PARSEDOUBLE '(' lista_Expr ')' {
            if ($3->numHijos != 1) {
                registrarError("Semántico", "Double.parseDouble requiere 1 argumento", "Global", yylloc.first_line, yylloc.first_column);
                $$ = nuevoPrimitivoExpresion(NULL, NULO);
            } else {
                $$ = nuevoParseDoubleExpresion($3->hijos[0]);
            }
        }
    | TOKEN_FLOAT_PARSEFLOAT '(' lista_Expr ')' {
            if ($3->numHijos != 1) {
                registrarError("Semántico", "Float.parseFloat requiere 1 argumento", "Global", yylloc.first_line, yylloc.first_column);
                $$ = nuevoPrimitivoExpresion(NULL, NULO);
            } else {
                $$ = nuevoParseFloatExpresion($3->hijos[0]);
            }
        }
    | TOKEN_ARRAYS_INDEXOF '(' lista_Expr ')' {
            if ($3->numHijos != 2) {
                registrarError("Semántico", "Arrays.indexOf requiere 2 argumentos", "Global", yylloc.first_line, yylloc.first_column);
                $$ = nuevoPrimitivoExpresion(NULL, NULO);
            } else {
                $$ = nuevoArraysIndexOfExpresion($3->hijos[0], $3->hijos[1]);
            }
        }
    | TOKEN_IDENTIFIER '.' TOKEN_IDENTIFIER '(' lista_Expr ')' {
        char msg[128]; snprintf(msg,sizeof(msg),"Método %s.%s no soportado", $1, $3); registrarError("Semántico", msg, "Global", yylloc.first_line, yylloc.first_column); $$ = nuevoPrimitivoExpresion(NULL, NULO);
        }
    | '(' expr ')' { $$ = $2; }
    | '(' tipoPrimitivo ')' '(' expr ')' { $$ = nuevoCastExpresion($2, $5); }
    | '(' tipoPrimitivo ')' TOKEN_IDENTIFIER { $$ = nuevoCastExpresion($2, nuevoIdentificadorExpresion($4)); }
    | '(' tipoPrimitivo ')' TOKEN_IDENTIFIER indices_list { $$ = nuevoCastExpresion($2, nuevoMultiArrayAccessExpresion($4, $5)); }
    | '(' tipoPrimitivo ')' primitivo { $$ = nuevoCastExpresion($2, $4); }
    | '(' tipoPrimitivo ')' TOKEN_IDENTIFIER '(' lista_Expr ')' { $$ = nuevoCastExpresion($2, nuevoLlamadaExpresion($4, $6)); }
    | '-' expr %prec NEG  { $$ =  nuevoUnarioExpresion($2);  }
    | '!' expr %prec '!'  { $$ =  nuevoNotExpresion($2); }
    | expr TOKEN_EQUALS expr { $$ = nuevoComparacionExpresion($1, $3); }
    | expr TOKEN_NEQUAL expr { $$ = nuevoDesigualdadExpresion($1, $3); }
    | expr '.' TOKEN_IDENTIFIER '(' lista_Expr ')' {
            if (strcmp($3, "equals") == 0) {
                if ($5->numHijos != 1) { registrarError("Semántico", "equals requiere 1 argumento", "Global", yylloc.first_line, yylloc.first_column); $$ = nuevoPrimitivoExpresion(NULL, NULO); }
                else $$ = nuevoStringEqualsExpresion($1, $5->hijos[0]);
            } else {
                char msg[128]; snprintf(msg, sizeof(msg), "Método %s no soportado", $3);
                registrarError("Semántico", msg, "Global", yylloc.first_line, yylloc.first_column);
                $$ = nuevoPrimitivoExpresion(NULL, NULO);
            }
        }
    | primitivo { $$ = $1; }
    | TOKEN_IDENTIFIER { $$ = nuevoIdentificadorExpresion($1); }
    | TOKEN_IDENTIFIER indices_list { $$ = nuevoMultiArrayAccessExpresion($1, $2); }
    | '{' lista_Expr '}' { $$ = nuevoArrayLiteralExpresion($2); }
    | '{' '}' { $$ = nuevoArrayLiteralVacioExpresion(); }
    | TOKEN_NEW tipoPrimitivo dims_list { $$ = nuevoMultiArrayNewExpr($2, $3); }
    | TOKEN_IDENTIFIER TOKEN_INC { $$ = nuevoAsignacionExpresion($1, nuevoSumaExpresion(nuevoIdentificadorExpresion(strdup($1)), nuevoPrimitivoExpresion(strdup("1"), INT))); }
    | TOKEN_IDENTIFIER TOKEN_DEC { $$ = nuevoAsignacionExpresion($1, nuevoRestaExpresion(nuevoIdentificadorExpresion(strdup($1)), nuevoPrimitivoExpresion(strdup("1"), INT))); }
    | TOKEN_INC TOKEN_IDENTIFIER { $$ = nuevoAsignacionExpresion($2, nuevoSumaExpresion(nuevoIdentificadorExpresion(strdup($2)), nuevoPrimitivoExpresion(strdup("1"), INT))); }
    | TOKEN_DEC TOKEN_IDENTIFIER { $$ = nuevoAsignacionExpresion($2, nuevoRestaExpresion(nuevoIdentificadorExpresion(strdup($2)), nuevoPrimitivoExpresion(strdup("1"), INT))); }
    | TOKEN_IDENTIFIER '(' lista_Expr ')' { $$ = nuevoLlamadaExpresion($1, $3); }
    | TOKEN_IDENTIFIER '(' ')' { $$ = nuevoLlamadaExpresion($1, NULL); }
    ;

primitivo: TOKEN_UNSIGNED_INTEGER { $$ =  nuevoPrimitivoExpresion($1, INT); }
    | TOKEN_STRING { $$ =  nuevoPrimitivoExpresion($1, STRING); }
    | TOKEN_REALF { $$ =  nuevoPrimitivoExpresion($1, FLOAT); }
    | TOKEN_REAL { $$ =  nuevoPrimitivoExpresion($1, DOUBLE); }
    | TOKEN_CHAR { $$ =  nuevoPrimitivoExpresion($1, CHAR); }
    | TOKEN_TRUE { $$ =  nuevoPrimitivoExpresion("T", BOOLEAN); }
    | TOKEN_FALSE { $$ =  nuevoPrimitivoExpresion("F", BOOLEAN); }
        | TOKEN_NULL { $$ = nuevoPrimitivoExpresion(NULL, NULO); }
    ;

tipoRetorno: TOKEN_DVOID { $$ = VOID; }
    | tipoPrimitivo { $$ = $1; }
    ;

tipoPrimitivo: TOKEN_DINT { $$ = INT; }
    | TOKEN_DFLOAT { $$ = FLOAT; }
    | TOKEN_DDOUBLE { $$ = DOUBLE; }
    | TOKEN_DSTRING { $$ = STRING; }
    | TOKEN_DCHAR { $$ = CHAR; }
    | TOKEN_DBOOLEAN { $$ = BOOLEAN; }
    ;

indices_list: '[' expr ']' { AbstractExpresion* l = nuevoListaExpresiones(); agregarHijo(l, $2); $$ = l; }
    | indices_list '[' expr ']' { agregarHijo($1, $3); $$ = $1; }
    ;   

dims_list: '[' expr ']' { AbstractExpresion* l = nuevoListaExpresiones(); agregarHijo(l, $2); $$ = l; }
    | dims_list '[' expr ']' { agregarHijo($1, $3); $$ = $1; }
    ;

dims_empty_1plus: '[' ']'            { $$ = 1; }
    | dims_empty_1plus '[' ']' { $$ = $1 + 1; }
    ;
%%

void yyerror(const char *s) {
    fprintf(stderr,
            "Illegal input %s en %d:%d\n",
            s,
            yylloc.first_line,
            yylloc.first_column);
    registrarError("Sintáctico", s, "Global", yylloc.first_line, yylloc.first_column);
}