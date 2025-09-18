%{
#include "parser.tab.h"

#include <stdio.h>
#include <string.h>

extern void yyerror(const char *s);

/* Contador de columna */
int yycolumn = 1;

/* Se ejecuta antes de cada accion, actualiza yylloc y columna */
#define YY_USER_ACTION                                   \
    yylloc.first_line   = yylineno;                      \
    yylloc.first_column = yycolumn;                      \
    yylloc.last_line    = yylineno;                      \
    yylloc.last_column  = yycolumn + yyleng - 1;         \
    yycolumn += yyleng;
%}

%option noyywrap yylineno nounput noinput

%x COMMENT_ML COMMENTLINEA

/* definiciones */
white_space       [ \t]*
digit             [0-9]
alpha             [A-Za-z_]
alpha_num         ({alpha}|{digit})
/* hex_digit         [0-9A-F] */
identifier        {alpha}{alpha_num}*
unsigned_integer  {digit}+
/* hex_integer       ${hex_digit}{hex_digit}* */
exponent          e[+-]?{digit}+
i                 {unsigned_integer}
real              ({i}\.{i}?|{i}?\.{i}){exponent}?
real_f            ({i}\.{i}?|{i}?\.{i}){exponent}?[fF]
string            \"([^"\n]|\\.)*\"
bad_string        \"([^"\n]|\\.)*
curly_l           \xE2\x80\x9C
curly_r           \xE2\x80\x9D
curly_string      {curly_l}[^\n\r]*{curly_r}

%%
"//"                     BEGIN(COMMENTLINEA);
<COMMENTLINEA>[^\n\r]+ 
<COMMENTLINEA><<EOF>>    { /* EOF dentro de //: terminar comentario sin error */ BEGIN(INITIAL); }
<COMMENTLINEA>[\n\r]     {yycolumn=1; BEGIN(INITIAL);}

"/*"                    BEGIN(COMMENT_ML);
<COMMENT_ML>[^*\n\r]+  /* skip */
<COMMENT_ML>[\n\r]     { yycolumn=1; }
<COMMENT_ML>"*/"       BEGIN(INITIAL);
<COMMENT_ML><<EOF>>    { BEGIN(INITIAL); }

if                  return(TOKEN_IF);
else                return(TOKEN_ELSE);
System.out.println  return(TOKEN_PRINT);
while               return(TOKEN_WHILE);
for                 return(TOKEN_FOR);
switch              return(TOKEN_SWITCH);
case                return(TOKEN_CASE);
default             return(TOKEN_DEFAULT);
break               return(TOKEN_BREAK);
continue            return(TOKEN_CONTINUE);
int                 return(TOKEN_DINT);
float               return(TOKEN_DFLOAT);
double              return(TOKEN_DDOUBLE);
String.valueOf      return(TOKEN_STRINGVALUEOF);
String.join         return(TOKEN_STRINGJOIN);
Arrays.indexOf      return(TOKEN_ARRAYS_INDEXOF);
Integer.parseInt    return(TOKEN_INTEGER_PARSEINT);
Double.parseDouble  return(TOKEN_DOUBLE_PARSEDOUBLE);
Float.parseFloat    return(TOKEN_FLOAT_PARSEFLOAT);
String              return(TOKEN_DSTRING);
boolean             return(TOKEN_DBOOLEAN);
final               return(TOKEN_FINAL);
null                return(TOKEN_NULL);
char                return(TOKEN_DCHAR);
true                return(TOKEN_TRUE);
false               return(TOKEN_FALSE);
return              return(TOKEN_RETURN);
new                 return(TOKEN_NEW);
void                return(TOKEN_DVOID);
public              return(TOKEN_PUBLIC);
static              return(TOKEN_STATIC);
length              return(TOKEN_LENGTH);
add                 return(TOKEN_ADD);
"++"                return(TOKEN_INC);
"--"                return(TOKEN_DEC);
"<<"                 return(TOKEN_SHIZQ);
">>"                 return(TOKEN_SHDER);
"=="                return(TOKEN_EQUALS);
"!="                return(TOKEN_NEQUAL);
"<="                return(TOKEN_LESSEQUAL);
">="                return(TOKEN_GREATEREQUAL);
"&&"                return(TOKEN_LAND);
"||"                return(TOKEN_LOR);
"<<="                return(TOKEN_SHLEFTEQUAL);
">>="                return(TOKEN_SHRIGHTEQUAL);
"+="                 return(TOKEN_MASEQUAL);
"-="                 return(TOKEN_MENOSEQUAL);
"*="                 return(TOKEN_MULEQUAL);
"/="                 return(TOKEN_DIVEQUAL);
"%="                 return(TOKEN_MODEQUAL);
"&="                 return(TOKEN_ANDEQUAL);
"|="                 return(TOKEN_OREQUAL);
"^="                 return(TOKEN_XOREQUAL);
"&"                  return('&');
"|"                  return('|');

{unsigned_integer}   {yylval.string = strdup(yytext); return(TOKEN_UNSIGNED_INTEGER);}
{real_f}             {
                                int len = yyleng - 1; /* quitar sufijo f/F */
                                char* s = (char*)malloc(len + 1);
                                memcpy(s, yytext, len);
                                s[len] = '\0';
                                yylval.string = s; return(TOKEN_REALF);
                            }
{real}               {yylval.string = strdup(yytext); return(TOKEN_REAL);} 
{string}             {
                        int maxlen = yyleng - 2; /* sin comillas */
                        char* buf = (char*)malloc(maxlen + 1);
                        int wi = 0;
                        for (int ri = 1; ri < yyleng - 1; ++ri) {
                            char c = yytext[ri];
                            if (c == '\\' && ri + 1 < yyleng - 1) {
                                char n = yytext[++ri];
                                switch (n) {
                                    case '"': buf[wi++] = '"'; break;
                                    case '\\': buf[wi++] = '\\'; break;
                                    case 'n': buf[wi++] = '\n'; break;
                                    case 'r': buf[wi++] = '\r'; break;
                                    case 't': buf[wi++] = '\t'; break;
                                    case 'b': buf[wi++] = '\b'; break;
                                    case 'f': buf[wi++] = '\f'; break;
                                    default:  buf[wi++] = n; break;
                                }
                            } else {
                                buf[wi++] = c;
                            }
                        }
                        buf[wi] = '\0';
                        yylval.string = buf; 
                        return(TOKEN_STRING);
                     }
{curly_string}       {
                        /* string entre comillas */
                        int start = 3; /* bytes de \xE2\x80\x9C */
                        int end = yyleng - 3; /* quitar \xE2\x80\x9D */
                        int maxlen = end - start;
                        char* buf = (char*)malloc(maxlen + 1);
                        int wi = 0;
                        for (int ri = start; ri < end; ++ri) {
                            char c = yytext[ri];
                            if (c == '\\' && ri + 1 < end) {
                                char n = yytext[++ri];
                                switch (n) {
                                    case '"': buf[wi++] = '"'; break;
                                    case '\\': buf[wi++] = '\\'; break;
                                    case 'n': buf[wi++] = '\n'; break;
                                    case 'r': buf[wi++] = '\r'; break;
                                    case 't': buf[wi++] = '\t'; break;
                                    case 'b': buf[wi++] = '\b'; break;
                                    case 'f': buf[wi++] = '\f'; break;
                                    default:  buf[wi++] = n; break;
                                }
                            } else {
                                buf[wi++] = c;
                            }
                        }
                        buf[wi] = '\0';
                        yylval.string = buf; 
                        return(TOKEN_STRING);
                     }
{bad_string}         yyerror("Unterminated string");

\'\\[nrtbf\\']\'     {
                        char c; 
                        switch(yytext[2]){
                            case 'n': c='\n'; break;
                            case 'r': c='\r'; break;
                            case 't': c='\t'; break;
                            case 'b': c='\b'; break;
                            case 'f': c='\f'; break;
                            case '\\': c='\\'; break;
                            case '\'': c='\''; break;
                            default: c = yytext[2];
                        }
                        yylval.string = malloc(2); yylval.string[0]=c; yylval.string[1]='\0';
                        return(TOKEN_CHAR);
                     }
\'\\u[0-9A-Fa-f]{4}\'      {
                                /* Unicode */
                                char hex[5]; memcpy(hex, yytext+3, 4); hex[4]='\0';
                                long code = strtol(hex, NULL, 16);
                                if (code < 0) code = 0; if (code > 0x10FFFF) code = 0xFFFD;
                                char buf[32]; snprintf(buf, sizeof(buf), "cp:%ld", code);
                                yylval.string = strdup(buf);
                                return(TOKEN_CHAR);
                            }
\'[^\\'\n\r]\'      { yylval.string = malloc(2); yylval.string[0]=yytext[1]; yylval.string[1]='\0'; return(TOKEN_CHAR); }

{identifier}         {yylval.string = strdup(yytext); return(TOKEN_IDENTIFIER);}

":"                  return(':');

[*/%+\-,.^()\[\]{}\;=\>\<\!]      return(yytext[0]);

{white_space}        /* do nothing */
[\n\r]               {yycolumn=1;}
.                    yyerror("Illegal input");

%%
