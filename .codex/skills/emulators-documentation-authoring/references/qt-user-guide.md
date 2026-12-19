# Guías de usuario de las interfaces Qt de EMULATORS

## Alcance y presentación

- Mantener la guía en inglés salvo petición expresa. Seguir el [contrato de la plantilla](template-contract.md) para portada, identidad gráfica, estilos, índice, paginación, anexos y listas finales.
- Incorporar el capítulo Qt después del prólogo y antes de los parámetros de arranque. Explicar primero cómo realiza el usuario cada tarea y dejar los detalles técnicos para la referencia y los anexos.
- Usar los nombres exactos de los menús, controles y acciones de la versión documentada. Indicar cuándo una opción depende del modelo, del dispositivo conectado o del estado de ejecución.
- Presentar como disponibles solo las funciones implementadas. Explicar las limitaciones que afecten al procedimiento y separar las comprobaciones realizadas de las pendientes.

## Estructura funcional de referencia

Adaptar el siguiente esquema a las funciones de cada máquina. Conservar los capítulos de referencia existentes y omitir los apartados que no procedan.

```text
Foreword
Using the <machine> Qt window
    Starting the emulator
    Selecting the machine and memory configuration
    Understanding the main window
    Controlling the emulation
    Using the keyboard
    Connecting peripherals
    Loading and saving files
    Using the Typewriter
    Configuring joysticks
    Using the mouse and other input devices
    Inspecting video and sound
    Displaying the grid
    Displaying diagnostic events
    Using the debugger
    Getting help
Using the remote console
    Starting the standalone emulator and the remote client
    Selecting the destination address and reply port
    Sending commands and checking their availability

1. Startup Parameters: Version Without a Local Console
2. Startup Parameters: Version With a Local Console
3. Command Console Reference
Appendices
    Command availability
    Keyboard reference
    Joystick reference
    Color palette
    Practical examples
Illustrations
Equations
```

## Contenido que debe revisarse

| Apartado | Información útil para el usuario |
|---|---|
| Arranque | Ejecutables, directorio de trabajo, opciones, valores predeterminados y ejemplos. |
| Modelos | Selección, configuración de memoria, ROM, idiomas y cuándo reiniciar. |
| Ventana y ejecución | Menús comunes y específicos, pausa, reanudación, pasos, reinicio y velocidad. |
| Teclado | Posiciones físicas, modificadores, combinaciones, distribuciones, teclas especiales y foco. |
| Periféricos | Identificadores, conexión, desconexión, estado y condiciones de uso. |
| Ficheros | Formatos por modelo y periférico, lectura, escritura y diferencia entre montar un medio y ejecutar un programa. |
| Typewriter | Preparación del fichero, ejemplo, activación y tratamiento de caracteres. |
| Joysticks | Índices físicos, destinos emulados, botones, asignaciones y recuperación de valores predeterminados. |
| Ratón y otros dispositivos | Configuración, acciones y restricciones de los dispositivos admitidos. |
| Vídeo y sonido | Consultas de chips, memoria gráfica, sprites, caracteres, eventos y controles de audio. |
| GRID | Índices, muestras de color, opciones y diferencias entre arranque, consola y Qt. |
| Depuración | CPU, memoria, interrupciones, puntos de ruptura y hooks. Explicar cómo evitar cambios accidentales. |
| Ayuda | Acceso a la guía y a la referencia de comandos. |
| Ejemplos y limitaciones | Procedimientos reproducibles, condiciones iniciales, resultado esperado y restricciones conocidas. |

## Fuentes de verificación

1. Seguir los puntos de entrada y la jerarquía de `Emulator` hasta los modelos, configuraciones y ROM disponibles.
2. Contrastar `QtMainWindow`, las implementaciones de QtConsole y la ventana derivada. Revisar la creación de cada acción, su habilitación y el método que la ejecuta.
3. Consultar las tablas de teclado, `InputOSSystem`, los constructores de periféricos y los lectores y escritores de formatos. Comprobar qué tipos puede devolver el periférico antes de documentar la grabación.
4. Recorrer `LocalConsole`, la cadena efectiva de `CommandBuilder` y los comandos invocados. Comparar las ayudas y los formateadores canónicos con la implementación.
5. Para la entrega, seguir la ruta del documento desde el proyecto de Visual Studio y `all.bat` hasta el instalador y la aplicación instalada.

## Tablas y ejemplos

Usar tablas cuando faciliten la consulta de ejecutables, configuraciones de memoria, teclas, periféricos, formatos, puertos y paletas. Para una paleta, obtener las muestras de la implementación del chip y comprobar el índice que usa realmente la pantalla.

Relacionar acciones de Qt con comandos equivalentes e indicar la disponibilidad por interfaz. Si una operación requiere varios pasos, explicar el orden y distinguir qué se introduce en la consola y qué se escribe en la máquina emulada.

Ejemplo de tabla de formatos para MSX Qt. Sustituir los datos por los de cada emulador y comprobar las condiciones de escritura.

| Peripheral | ID | Format | Load | Save |
|---|---|---|---|---|
| Typewriter | 10 | .key | Yes | No |
| Datasette Injection | 101 | .cas | Yes | Yes, when cassette data is available |

## Capturas e ilustraciones

- Capturar la aplicación real con el modelo y la configuración adecuados. Priorizar la ventana principal y los diálogos que aclaren pasos importantes. Ajustar la cantidad al contenido.
- Limitar la captura a la aplicación. Evitar datos privados y ventanas ajenas. Comprobar la legibilidad al tamaño final de impresión.
- Colocar cada captura cerca de la explicación. Numerar las leyendas con campos `SEQ Illustration`, usar referencias `REF` y actualizar la lista de ilustraciones.
- Sustituir las capturas que ya no representen la operación descrita. Si el usuario aplaza la ejecución, señalar las imágenes pendientes.

## Consola remota y distribución

Si existe un cliente remoto, presentar su uso por separado de la ventana Qt. Aplicar la matriz por ejecutable del [skill de documentación](../SKILL.md) y distinguir los parámetros del cliente y del emulador en los ejemplos.

Cuando se autorice publicar, seguir las rutas de `all.bat` y de los instaladores SDL2 y SDL3. Comparar byte a byte cada copia de la guía y las ayudas con el original correspondiente, incluidos los cambios de nombre del monitor. Registrar por separado la revisión de scripts, los ficheros preparados y las comprobaciones realizadas sobre el paquete instalado.

## Verificación y entrega

- Contrastar los nombres de las acciones, rutas de menú, opciones de arranque, identificadores y extensiones con las fuentes anteriores. Revisar los ejemplos para el modelo indicado y ejecutar las comprobaciones autorizadas.
- Verificar las diferencias entre la ventana Qt, la consola local, el canal remoto y la máquina emulada. Revisar la coherencia con las ayudas de arranque y de comandos.
- Seguir el [procedimiento de documentación](../SKILL.md) para actualizar los campos en Word, validar la estructura y revisar visualmente todas las páginas.
- Comprobar la ubicación canónica y las rutas de distribución. Al publicar, comparar las copias con la guía verificada y abrir la guía y la referencia de comandos desde Help.
- Registrar qué se comprobó, sobre qué modelos y versiones, y qué quedó aplazado.
