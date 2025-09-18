#include "ast/AbstractExpresion.h"
#include "ast/nodos/builders.h"
#include "context/context.h"
#include "context/result.h"
#include "context/errores.h"
#include "ast/nodos/expresiones/expresiones.h"

#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>
#include "parser.tab.h"

static Result and_error(AbstractExpresion* self, Context* context, Result li, Result rd, const char* msg) {
	char buf[200];
	snprintf(buf, sizeof(buf), "%s (izq=%s, der=%s)", msg,
			 labelTipoDato[li.tipo], labelTipoDato[rd.tipo]);
	registrarError("Semántico", buf,
				   context && context->ambito ? context->ambito : "Global",
				   self->linea, self->columna);
	return nuevoValorResultadoVacio();
}

static Result interpretAnd(AbstractExpresion* self, Context* context) {
	ExpresionLenguaje* nodo = (ExpresionLenguaje*) self;
	Result li = calcularResultadoIzquierdo(nodo, context);
	if (!li.valor) {
		registrarError("Semántico", "Operador '&&' con operando izquierdo NULL",
					   context && context->ambito ? context->ambito : "Global",
					   self->linea, self->columna);
		return nuevoValorResultadoVacio();
	}
	if (li.tipo != BOOLEAN) {
		Result dummy = { .valor = NULL, .tipo = NULO };
		return and_error(self, context, li, dummy, "Operador '&&' requiere boolean");
	}

	if (!(*(bool*)li.valor)) {
		bool* out = malloc(sizeof(bool));
		*out = false;
		return nuevoValorResultado(out, BOOLEAN);
	}
	Result rd = calcularResultadoDerecho(nodo, context);
	if (!rd.valor) {
		registrarError("Semántico", "Operador '&&' con operando derecho NULL",
					   context && context->ambito ? context->ambito : "Global",
					   self->linea, self->columna);
		return nuevoValorResultadoVacio();
	}
	if (rd.tipo != BOOLEAN) {
		return and_error(self, context, li, rd, "Operador '&&' requiere boolean");
	}
	bool* out = malloc(sizeof(bool));
	*out = (*(bool*)li.valor) && (*(bool*)rd.valor);
	return nuevoValorResultado(out, BOOLEAN);
}

AbstractExpresion* nuevoAndExpresion(AbstractExpresion* izquierda, AbstractExpresion* derecha) {
	ExpresionLenguaje* n = nuevoExpresionLenguaje(interpretAnd, izquierda, derecha);
	extern struct YYLTYPE yylloc;
	n->base.linea = yylloc.first_line;
	n->base.columna = yylloc.first_column;
	setTag((AbstractExpresion*)n, "And");
	return (AbstractExpresion*)n;
}
