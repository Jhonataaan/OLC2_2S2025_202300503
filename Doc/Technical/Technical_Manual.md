<div align="center">

**UNIVERSIDAD DE SAN CARLOS DE GUATEMALA**  
**FACULTAD DE INGENIERÍA**  
**ORGANIZACIÓN DE LENGUAJES Y COMPILADORES 2**  

**CATEDRÁTICO:** (Nombre del catedrático)  
**ESTUDIANTE:** JHONATAN IVÁN GUOZ TUBAC  **CARNÉ:** 202300503  
**GUATEMALA, (Fecha de entrega)**

---

# Manual Técnico · Intérprete del Lenguaje (Proyecto 1)

<sub>Versión 1.0 · Documento técnico estructurado</sub>

</div>

---

## 1. Introducción
En el aprendizaje de compiladores suele ser difícil “ver” cómo las ideas teóricas (tokens, gramáticas, árboles, tipos, ámbitos) se transforman en un sistema vivo que ejecuta código. Este proyecto, JavaLang, cierra esa brecha implementando un intérprete educativo escrito en C que procesa un subconjunto estructurado de un lenguaje tipo Java. El sistema recorre todas las fases clave: análisis léxico, análisis sintáctico, construcción de un Árbol de Sintaxis Abstracta (AST), verificación semántica (tipos, ámbitos, retornos, índices), ejecución interpretada y generación de reportes formales.

El resultado es una plataforma compacta que permite experimentar con funciones, control de flujo, arreglos multidimensionales y utilidades de conversión, observando simultáneamente el AST, la tabla de símbolos y los errores (con línea y columna) en una interfaz gráfica. El enfoque prioriza claridad estructural, trazabilidad de cada nodo al código fuente y una base extensible para futuras ampliaciones académicas.

---
## 2. Objetivos

### 2.1 Objetivo General
Desarrollar un intérprete académico que demuestre de extremo a extremo el ciclo de análisis y ejecución de un lenguaje imperativo tipado, evidenciando la relación entre el código fuente, su representación interna y los resultados de ejecución.

### 2.2 Objetivos Específicos
1. Implementar un analizador léxico y sintáctico automatizados (Flex/Bison) con localización precisa (línea/columna).
2. Construir un AST modular que represente de forma clara expresiones, instrucciones y estructuras de control.
3. Gestionar ámbitos anidados y una tabla de símbolos confiable (sin duplicados) para variables y funciones.
4. Validar tipos, retornos, índices de arreglos y uso correcto de break/continue en su contexto.
5. Soportar control de flujo (if/else, while, for, foreach, switch) y funciones recursivas.
6. Incorporar arreglos unidimensionales y multidimensionales con vistas parciales (indexación incompleta) sin copias.
7. Integrar utilidades incorporadas (parseo numérico, conversión y operaciones sobre cadenas y arreglos) relevantes al aprendizaje.
8. Acumular y presentar errores semánticos sin abortar prematuramente la ejecución general.
9. Producir reportes estructurados (errores, símbolos, AST) listos para análisis y evaluación.
10. Ofrecer una interfaz gráfica simple que unifique ejecución y visualización.
11. Mantener un diseño mantenible y extensible para experimentación posterior.

---
## 3. Alcances del Sistema

El sistema cubre un conjunto representativo pero acotado de características, suficiente para ilustrar el ciclo completo de un intérprete:

- Tipos primitivos y literales: int, float, double, boolean, char, String, null.
- Declaraciones y asignaciones con tipado estático simple.
- Expresiones aritméticas, relacionales, lógicas y concatenación de cadenas.
- Control de flujo estructurado: if/else, while, for, foreach, switch/case, break, continue, return.
- Funciones con parámetros, retorno tipado y recursión directa.
- Arreglos 1D y N-D: creación (literal / new), acceso completo e indexación parcial (vista), longitud y búsqueda.
- Built-ins esenciales: parseInt, parseDouble, parseFloat, String.valueOf, String.join, Arrays.indexOf, add, length.
- Reportes: tabla de símbolos (identificador, clase, ámbito, tipo, posición), errores (tipo, mensaje, línea, columna) y AST textual.
- Interfaz gráfica para mostrar resultados y navegar reportes.

Fuera de alcance deliberado: clases/objetos, herencia, genéricos, excepciones, hilos, optimizaciones avanzadas, módulos y manejo de archivos externos.

---
## 4. Especificaciones Técnicas

### 4.1 Requisitos de Software
- **Sistema Operativo:** GNU/Linux (validado en Ubuntu 22.04).
- **Compilador:** GCC (C estándar suficiente con soporte de warnings estrictos recomendados).
- **Generadores:** Flex (lexer), Bison (parser con %locations).
- **Interfaz:** GTK+ 3 para la GUI (visualización de AST, símbolos, errores).
- **Automatización:** Make para compilación y limpieza.

### 4.2 Requisitos de Hardware
- CPU de un núcleo (interpretación ligera).
- 256 MB RAM (uso reducido de memoria dinámica).
- <10 MB de almacenamiento (fuentes + binario + pruebas).

---
## 5. Descripción de la Solución
La solución se concibió como una cadena transparente donde cada etapa deja “huellas” que pueden observarse y validarse. El punto de partida es siempre el código fuente ingresado por el estudiante: texto plano que todavía no tiene estructura formal. En lugar de saltar rápidamente a la ejecución, el diseño fuerza a que la información fluya por capas claramente diferenciadas, permitiendo detenerse —si se desea— en cada una para comprender qué está ocurriendo.

Primero, el análisis léxico transforma caracteres en unidades mínimas significativas (tokens) mientras anota con precisión su origen (línea y columna). Esta decisión no es decorativa: esas coordenadas se arrastran intencionalmente hacia adelante para que cualquier nodo del árbol pueda “explicar” de dónde surgió. A continuación, el parser aplica la gramática y, en lugar de limitarse a validar sintaxis, construye un Árbol de Sintaxis Abstracta (AST) donde cada nodo encapsula intención semántica (una suma, una llamada, una declaración) y preserva su posición de origen. El AST es, en esencia, la columna vertebral de todo el sistema: suficientemente expresivo para ejecutar, suficientemente limpio para estudiar.

Con el árbol en mano, se inicia una fase de registro y organización. Se crean contextos enlazados que modelan ámbitos anidados (global, funciones, bloques de control). Cada símbolo (variable o función) se ingresa en una tabla que evita duplicados y normaliza nombres de ámbito para que los reportes sean legibles. Esta estructura no solo sirve a la verificación de usos posteriores, sino que se expone como salida directa para análisis académico: ver quién vive dónde y por qué.

Paralelamente, se ejecutan validaciones semánticas puntuales: tipos incompatibles, retornos ausentes, índices fuera de rango evidente, usos indebidos de control. En lugar de abortar con el primer error, la estrategia prioriza la recolección acumulativa: cada problema se registra, se categoriza y se sigue avanzando siempre que la consistencia estructural no se comprometa. Este enfoque fue elegido porque el objetivo pedagógico es maximizar retroalimentación en una sola corrida.

Cuando llega el momento de “dar vida” al programa, no se genera bytecode ni una forma intermedia compleja. El intérprete recorre el AST directamente (tree‑walk). Esta elección deliberada reduce capas cognitivas y facilita que el estudiante correlacione un fragmento de código con la función interpret correspondiente. Las estructuras de datos para arreglos multidimensionales agregan una capa adicional interesante: vistas parciales sin copia permiten mostrar que es posible manipular subconjuntos estructurados eficientemente sin introducir conceptos avanzados de memoria que distraigan del objetivo central.

Cada resultado computado se encapsula en una estructura unificada (Result) que transporta tipo, forma (en caso de arreglos), banderas de error y datos. Este “contenedor” evita proliferación de funciones ad‑hoc y hace explícito el contrato entre nodos del AST —de nuevo, privilegia claridad sobre micro‑optimizaciones.

Al finalizar la ejecución (o incluso si hubo errores recuperables), el sistema dispone de tres productos observables: el AST (como representación textual navegable), la tabla de símbolos y la lista alineada de errores. La interfaz gráfica actúa únicamente como vitrina: no impone lógica adicional, sino que organiza la evidencia del proceso completo para que el estudiante pueda reconstruir mentalmente la travesía desde el código hasta los resultados.

En síntesis, la solución no persigue un máximo de características, sino un máximo de transparencia: cada fase construye sobre la anterior sin destruirla, los datos fluyen con su contexto de origen y las decisiones (tree‑walk, vistas de arreglos, reportes alineados) se subordinan a la meta educativa de hacer visible aquello que usualmente permanece opaco en un intérprete tradicional.

---
## 6. Lógica del Sistema

Organizado por carpetas y tipos de archivos para que se vea rápido qué hace cada parte.

### 6.1 Entrada / GUI
![alt text](image-1.png)
- `main.c`: crea ventana, botones (Abrir, Ejecutar, Reportes) y áreas de código/salida.
- Ejecutar: limpia registros, pasa texto a lexer/parser, crea contexto y llama a `ejecutarPrograma`.
- Genera `ast.txt` y `ast.dot` para ver el árbol; si hay Graphviz se puede sacar PNG.

### 6.2 Analyzer (src/analyzer)
![alt text](image-2.png)
- `lexer.l`: convierte texto a tokens, marca línea/columna, reconoce palabras clave, números, strings, chars, built‑ins y comentarios.
- `parser.y`: gramática; arma el AST, crea nodos de expresiones e instrucciones, maneja arrays, control de flujo y recupera tras errores.

### 6.3 AST Base (src/ast)
![alt text](image-3.png)
- `AbstractExpresion`: estructura común (hijos, línea, columna, tag, interpret).
- `ast_dump`: exporta AST en texto y DOT.
- `builders.h`: funciones helper para crear nodos sin repetir código.

### 6.4 Expresiones (src/ast/nodos/expresiones)
![alt text](image.png)
- General: expresiones que devuelven un valor (números, cadenas, bool, llamadas, arrays, casts).

#### Aritméticas (aritmeticas/)
![alt text](image-4.png)
- Archivos como `suma.c`, `resta.c`, `multiplicacion.c`, `division.c`, `modulo.c` y `unitario.c` realizan operaciones básicas y promociones simples.
- Incluye parseo numérico (`parse_int.c`, `parse_float.c`, `parse_double.c`) y utilidades de cadenas (`string_valueof.c`, `string_join.c`).

#### Comparaciones (comparaciones/ y relacionales/)
![alt text](image-5.png)
![alt text](image-6.png)
- Relacionales: `<`, `>`, `<=`, `>=` en archivos separados (`less_than.c`, etc.).
- Igualdad / diferencia sobre números y cadenas (`comparacion.c`, `string_equals.c`).

#### Lógicas (logicas/)
![alt text](image-7.png)
- `and.c`, `or.c`, `not.c` aplican corto‑circuito simple.

#### Bit a Bit (bitabit/, bitwise/)
![alt text](image-9.png)
- Operaciones a nivel de bits (AND, OR, XOR, shifts) sobre enteros.

#### Arrays y Matrices
![alt text](image-10.png)
- `array_literal.c`, `array_access.c`, `array_elem_assign.c` gestionan creación, acceso y asignación.
- `multi_array.c`, `matrix_access.c`, `matrix_elem_assign.c` para N‑D y matrices.

#### Terminales / Básicas
![alt text](image-11.png)
- `primitivos.c`, `listaExpresiones.c`, `llamadaFuncion.c` manejan literales, listas y llamadas.

### 6.5 Instrucciones (src/ast/nodos/instrucciones)
![alt text](image-12.png)
- `instrucciones.c`: lista contenedora de sentencias.
- `asignacion.c`: asigna valores a variables existentes.
- `declaracion.c` / `declaracion_constante.c`: registro de variables y constantes.
- `print.c`: salida tipo System.out.println.
- `funcion.c`: definición de funciones (nombre, parámetros, cuerpo y tipo).
- `bloque.c`: agrupa sentencias y crea nuevo ámbito.

### 6.6 Control de Flujo (Flujo/)
![alt text](image-13.png)
- `if.c`: condiciones con rama opcional else.
- `while.c`: repetición basada en una condición booleana.
- `for.c`: manejos clásico (init; cond; update).
- `foreach.c`: recorre elementos de un array/matriz.
- `switch.c`: selección múltiple con casos y default.

### 6.7 Transferencia (transferencia/)
![alt text](image-14.png)
- `break.c`: sale de loop o switch.
- `continue.c`: salta a la siguiente iteración de un loop.
- `return.c`: devuelve valor (o vacío) y corta la función.

### 6.8 Estructuras (estructuras/)
![alt text](image-15.png)
- `vectores.c`, `matrix_new.c`, `array_new.h`: creación de arreglos / matrices.
- Ajuste de dimensiones y registro para la tabla de símbolos.

### 6.9 Built‑ins de Arrays y Strings
![alt text](image-16.png)
- `arrays_length.c`: obtiene longitud (primera dimensión para N‑D).
- `arrays_index_of.c`: busca posición de un elemento.
- `arrays_add.c`: agrega elemento (tipo push simple).
- `string_join.c`, `string_valueof.c`: utilidades de cadenas.

### 6.10 Contexto (src/context)
![alt text](image-17.png)
- `context.c`: crea y encadena ámbitos (global, función, bloque) y lleva contadores para validar break/continue.
- `tablaSimbolos.c`: registra id, tipo, clase, dimensiones y ámbito; evita duplicados y genera tablas alineadas.
- `errores.c`: guarda tipo, mensaje, ubicación; genera listado alineado.
- `result.h/.c`: estructura común de resultados (tipo, flags, arrays, shape) y constructores.
- `definiciones.h`: enums y tipos base.

### 6.11 Runtime
- `run.h` (+ implementación correspondiente): primera pasada registra funciones, luego ejecuta `main`.
- Interpretación directa (tree‑walk) sin bytecode.

### 6.13 Build
- Makefile: genera archivos de Flex/Bison, compila a objetos en `build/` y enlaza ejecutable.
- Objetivos: `make` (compilar), `clean` (limpiar).


---
## 7. Flujo de Ejecución

1. Carga del código fuente.
2. Lexer produce tokens con posiciones.
3. Parser construye AST y llena tabla de símbolos básica.
4. Se crea contexto global y se registran funciones.
5. Interpretación top–down: declaraciones, luego main / punto de entrada.
6. Durante ejecución: resolución de variables, evaluación de expresiones, control de flujo y manipulación de arrays.
7. Recolección de errores semánticos (sin abortar ejecución global cuando es seguro continuar).
8. Generación de reportes y visualización.

---