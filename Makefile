SRC     := src
BUILD   := build

CC      := gcc
BISON   := bison
FLEX    := flex
GTK_CFLAGS := $(shell pkg-config --cflags gtk+-3.0)
GTK_LIBS   := $(shell pkg-config --libs gtk+-3.0)
CFLAGS  := -I$(SRC) -I$(BUILD) -Wall -Wextra $(GTK_CFLAGS)

.DEFAULT_GOAL := all

# Buscar todos los .c en src
SRC_FILES := $(shell find $(SRC) -name '*.c')

# Archivos generados por Bison y Flex
BISON_C := $(BUILD)/parser.tab.c
BISON_H := $(BUILD)/parser.tab.h
LEX_C   := $(BUILD)/lex.yy.c

# Objetos finales
OBJ_SRC := $(patsubst $(SRC)/%.c,$(BUILD)/%.o,$(SRC_FILES))
OBJ_GEN := $(BUILD)/parser.tab.o $(BUILD)/lex.yy.o
OBJ_ALL := $(OBJ_SRC) $(OBJ_GEN)

//PRUEBA EN RAMA SOLUCION
all: $(BUILD)/javalang

$(BUILD):
	mkdir -p $(BUILD)

# Generar parser (src/analyzer/parser.y)
$(BISON_C) $(BISON_H) $(BUILD)/parser.output: $(SRC)/analyzer/parser.y | $(BUILD)
	$(BISON) -d -v --locations -o $(BISON_C) $<

# Generar lexer (src/analyzer/lexer.l)
$(LEX_C): $(SRC)/analyzer/lexer.l $(BISON_H) | $(BUILD)
	$(FLEX) -o $@ $<

# Compilar .c de src a .o
$(BUILD)/%.o: $(SRC)/%.c $(BISON_H) | $(BUILD)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# Compilar .c generados por Bison/Flex a .o
$(BUILD)/parser.tab.o: $(BISON_C) $(BISON_H)
	$(CC) $(CFLAGS) -c $(BISON_C) -o $@

$(BUILD)/lex.yy.o: $(LEX_C)
	$(CC) $(CFLAGS) -c $(LEX_C) -o $@

# Enlazar usar main.c
$(BUILD)/javalang: $(OBJ_ALL)
	$(CC) $(CFLAGS) -o $@ $^ $(GTK_LIBS) -lm

clean:
	rm -rf $(BUILD)

.PHONY: all clean