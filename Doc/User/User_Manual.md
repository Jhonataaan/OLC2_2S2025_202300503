<div align="center">

**UNIVERSIDAD DE SAN CARLOS DE GUATEMALA**  
**FACULTAD DE INGENIERÍA**  
**ORGANIZACIÓN DE LENGUAJES Y COMPILADORES 2**  

**CATEDRÁTICO:** (Nombre del catedrático)  
**ESTUDIANTE:** JHONATAN IVÁN GUOZ TUBAC  **CARNÉ:** 202300503  
**GUATEMALA, (Fecha de entrega)**

---

# Manual de Usuario · Intérprete JavaLang

<sub>Guía práctica para escribir, ejecutar y leer resultados (.usl)</sub>

</div>

---

## Tabla de Contenido
1. Objetivo del Sistema
2. Objetivos Específicos
3. Introducción
4. Información General del Sistema
5. Requisitos del Sistema
6. Instalación
7. Uso de la Interfaz
   - 7.1 Crear un Archivo Nuevo
   - 7.2 Abrir un Archivo Existente
   - 7.3 Editar Código
   - 7.4 Ejecutar
   - 7.5 Ver Reportes

---

## 1. Objetivo del Sistema
Proporcionar un intérprete sencillo para practicar un mini lenguaje tipo Java: escribir código, ejecutarlo y ver rápidamente errores, símbolos y el árbol (AST) generado.

## 2. Objetivos Específicos
1. Permitir cargar / escribir código fuente `.usl`.
2. Ejecutar el código y mostrar la salida estándar.
3. Mostrar errores con línea y columna.
4. Listar variables y funciones declaradas (tabla de símbolos).
5. Visualizar el AST en texto y exportar a imagen (opcional con Graphviz).

## 3. Introducción
Este manual explica paso a paso cómo usar la interfaz gráfica: abrir un archivo, ejecutar, revisar errores y explorar el AST. No necesitas conocer internamente cómo está hecho el intérprete; aquí solo se muestra lo esencial para trabajar tus prácticas.

## 4. Información General del Sistema
Formato de archivos: extensión `.usl` (texto plano).  
Entradas: código con declaraciones, funciones y arreglos.  
Salidas: consola (prints), reportes (errores, símbolos, AST).  
Requisitos opcionales: Graphviz instalado para generar `ast.png`.

## 5. Requisitos del Sistema
### Hardware (mínimo)
- CPU básica (1 núcleo)
- 256 MB RAM libres
- <10 MB almacenamiento
### Software
- Linux (probado en Ubuntu 22.04)
- Dependencias ya compiladas vía `make`
- Graphviz (opcional) para PNG del AST

## 6. Instalación
1. Clonar o descargar el proyecto.
2. Abrir una terminal en la carpeta raíz.
3. Ejecutar `make` 
4. Ejecutar `./build/javalang`.

## 7. Uso de la Interfaz
### 7.1 Crear un Archivo Nuevo
1. A el programa.
2. El editor le aparecerá vacío, de caso contrario puede eliminar lo que está en este con Ctrl+A posterior presionar Delet
3. Escribe tu función principal:
   ```
   public static void main(){
	   System.out.println("Hola");
   }
   ```
4. Estructura del archivo.usl
![alt text](image.png)

5. Puede tener declaración de funciones fuera del main, pero    para ejecución únicamente dentro de la función main


### 7.2 Abrir un Archivo Existente
1. Interfaz principal al iniciar:
   <div align="center">
   <img src="image-3.png" alt="Interfaz principal" width="520"/>
   <br/><sub>Figura 2. Interfaz inicial</sub>
   </div>
2. Haz clic en el botón “Abrir”.
   <div align="center">
   <img src="image-2.png" alt="Botón Abrir" width="300"/>
   <br/><sub>Figura 3. Botón para abrir archivo</sub>
   </div>
3. Selecciona un archivo con extensión `.usl` válido.
   <div align="center">
   <img src="image-4.png" alt="Selección de archivo .usl" width="480"/>
   <br/><sub>Figura 4. Selección de archivo fuente</sub>
   </div>
4. Verifica que contenga `public static void main()`.
   <div align="center">
   <img src="image-5.png" alt="Validación de main" width="480"/>
   <br/><sub>Figura 5. Verificación de función main</sub>
   </div>

### 7.3 Editar Código
- Escribe directamente sobre el editor como en un bloc de notas.
   <div align="center">
   <img src="image-6.png" alt="Edición de código" width="520"/>
   <br/><sub>Figura 6. Edición directa del código</sub>
   </div>

- No es obligatorio guardar antes de ejecutar (el intérprete usa el contenido actual en memoria).

### 7.4 Ejecutar
1. Presiona “Ejecutar”.
   <div align="center">
   <img src="image-7.png" alt="Botón Ejecutar" width="360"/>
   <br/><sub>Figura 7. Ejecución del programa</sub>
   </div>
2. Si no hay errores, la salida aparece a la derecha (zona de solo lectura).
   <div align="center">
   <img src="image-9.png" alt="Salida estándar" width="520"/>
   <br/><sub>Figura 8. Resultado de la ejecución</sub>
   </div>
3. Todo lo impreso mediante `System.out.println` se mostrará ahí.

### 7.5 Ver Reportes
1. Haz clic en “Reportes”.
   <div align="center">
   <img src="image-10.png" alt="Ventana de reportes" width="480"/>
   <br/><sub>Figura 9. Acceso a reportes</sub>
   </div>
2. En la ventana emergente selecciona el tipo de reporte que deseas.

#### 7.5.1 Tabla de Símbolos
Muestra cada símbolo con: ID, tipo (variable, función), tipo de dato, ámbito (global / función), y ubicación (línea, columna).
<div align="center">
<img src="image-11.png" alt="Tabla de símbolos" width="520"/>
<br/><sub>Figura 10. Reporte de símbolos</sub>
</div>

#### 7.5.2 Errores
Lista errores sintácticos/semánticos con línea, columna, descripción y ámbito para ubicar rápidamente el problema.
<div align="center">
<img src="image-8.png" alt="Reporte de errores" width="520"/>
<br/><sub>Figura 11. Reporte de errores</sub>
</div>

#### 7.5.3 AST y PNG
Visualiza el árbol abstracto que representa la estructura del programa. Cada nodo refleja una instrucción, declaración o expresión.
<div align="center">
<img src="image-12.png" alt="Vista textual del AST" width="520"/>
<br/><sub>Figura 12. Vista textual del AST</sub>
</div>

Para generar la imagen PNG del árbol:
1. Presiona “Generar PNG”.
2. Se crea el archivo `ast.png` en la carpeta raíz.
<div align="center">
<img src="image-13.png" alt="Botón generar PNG" width="360"/>
<br/><sub>Figura 13. Generación del PNG</sub>
</div>
Resultado esperado:
<div align="center">
<img src="image-14.png" alt="AST en formato PNG" width="520"/>
<br/><sub>Figura 14. AST visual en PNG</sub>
</div>

---