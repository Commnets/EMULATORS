---
name: emulators-qt-console-builder
description: Crea, integra, documenta y empaqueta consolas Qt para emuladores existentes de EMULATORS. Reutiliza QtConsole y adapta comandos, iconos, pantalla SDL, Visual Studio, qt.conf, guía de usuario, ayuda e instalador de cada máquina. Úsalo al añadir una variante EmulatorQt o completar su integración, documentación y distribución.
---

# Crear una consola Qt para EMULATORS

Implementa la variante Qt de una máquina existente usando la biblioteca común `QtConsole`. Toma `emulators/C64EmulatorQt` como ejemplo operativo y deriva las decisiones de máquina del emulador solicitado. Para crear el hardware o el núcleo de una máquina, usa `emulators-new-machine` o `emulators-machine-core-builder`.

## 1. Identificar qué hay que adaptar

- Revisa el ejecutable autónomo, su variante de consola, la clase `Emulator`, la ventana `Screen` y el instalador de la máquina. Localiza los modelos, opciones de arranque, dimensiones y proporción de vídeo, icono, ROM/BIOS y archivos requeridos en ejecución. Confirma los nombres de proyectos y recursos en el árbol actual.
- Sigue la cadena efectiva de `CommandBuilder` desde la máquina hasta la familia y `StandardCommandBuilder`. Comprueba qué servicios pertenecen exclusivamente a `LocalConsole`; para los que ya proporciona `Emulator`, usa ese API en Qt. Contrasta los comandos con sus `.hlp`, sus `.fmt` y su implementación.
- Decide qué casos cubre `QtMainWindow` con sus extensiones existentes. Extiende la biblioteca común sólo si la responsabilidad se comparte entre máquinas. Mantén en la ventana derivada las reglas del modelo, los filtros de formatos, la identificación de periféricos y los comandos específicos. Respeta las convenciones de `emulators-framework-cpp-style`.
- Localiza la guía canónica de la máquina. Revisa sus apartados, las ayudas local y remota y el texto de arranque `/h`. Identifica las operaciones que habrá que documentar al incorporar o modificar la interfaz Qt.

## 2. Integrar la ventana y el núcleo

- Crea el proyecto con el patrón `<Máquina>EmulatorQt` y una ventana derivada de `MCHEmul::QtMainWindow`. Reutiliza los menús comunes, los diálogos de medios y depuración, About y el indicador de FPS y velocidad de CPU.
- Pon las acciones exclusivas en el menú de la máquina, antes de Help. Usa el visor común para consultas y el ejecutor existente para cambios. Para una acción binaria, lee el estado actual al abrir el menú y después de ejecutar el comando. Conecta `QAction::triggered` cuando actualizar la marca con `setChecked()` deba limitarse a reflejar el estado. Pide parámetros sólo cuando el comando los necesite. Evita duplicar controles ya cubiertos por otro menú.
- Cuando el ejecutable admita varios modelos, toma el nombre del modelo que el emulador inicializó y úsalo en el título de la ventana y el menú de máquina. Si conviene mostrar una revisión de ROM, añádela al título y usa el nombre del modelo en el menú. En ZX80/ZX81, las revisiones del ZX81 se distinguen en el título y comparten el menú ZX81. Comprueba los modelos y revisiones seleccionables, así como el arranque por defecto.
- Para Connect y Load, usa el catálogo de periféricos del modelo activo y sus formatos admitidos. Valida el tipo decodificado y la compatibilidad con el modelo, también cuando se indica la ruta a mano. Comprueba que una carga rechazada conserva el medio montado. Para Save As, declara sólo los formatos que el periférico puede devolver y que realmente se pueden escribir. Usa el tipo decodificado del fichero montado y el estado del periférico en ejecución.
- Reutiliza el icono de la variante autónoma o de consola de la misma máquina. Decláralo en el `.rc` del proyecto para el ejecutable y configura el icono de `QApplication` antes de construir la ventana principal. El C64 lee el icono incrustado con `QFileIconProvider`. Conserva la marca y la versión de About tal como las administra QtConsole.
- Crea `QApplication` antes de inicializar SDL. Aplica la configuración de DPI de Qt 5 antes de construir la aplicación cuando el kit lo requiera. Declara primero la ventana Qt y luego el emulador. Pasa `window.screenWindow()` al constructor del emulador para que `Screen` use el HWND prestado. Si falta esa vía en la máquina, añade el parámetro opcional a su cadena de construcción y conserva la creación de pantalla autónoma como comportamiento predeterminado.
- Configura el registro, el formateador principal y las opciones de arranque de la máquina. Trata un fallo de inicialización mostrando el error y terminando sin dejar un temporizador activo. Con la inicialización completa, muestra la ventana, vincula el emulador y arranca con `startEmulation()`. Después de `app.exec()`, llama a `setEmulator(nullptr)` antes de destruir el emulador. Sigue las ramas SDL2 y SDL3 existentes y deja que Qt gestione el bucle de Windows. El núcleo sigue contabilizando los ciclos y el reloj emulado.
- Usa las dimensiones y la proporción que expone la `Screen` del modelo. Reutiliza el ajuste inicial de `QtMainWindow` para llenar el widget central con el DPI del monitor y conservar el marco estándar de Windows. Al redimensionar, conserva la proporción y deja que la presentación SDL añada bandas si hacen falta. Incluye modelos con geometrías distintas cuando existan.
- Reutiliza el filtro de entrada de QtConsole. La ventana derivada decide qué teclas y eventos de ratón acepta la máquina. Conserva los atajos de Qt, la liberación de botones y teclas al perder foco, la conversión de coordenadas del panel y la gestión de foco de los joysticks. Valida la correspondencia entre índice del mando anfitrión y puerto emulado cuando la máquina la utilice.

Comprueba que `/h` se atiende antes de inicializar la emulación y que la ventana llama a `showStartupHelp`. El diálogo debe obtener las opciones comunes y específicas mediante `printOutParameters` y ofrecer únicamente las que admite esa variante Qt. Documenta la invocación y el diálogo de arranque en la guía. No presupongas que existe una acción equivalente en el menú Help.

## 3. Documentar la interfaz

- Aplica [emulators-documentation-authoring](../emulators-documentation-authoring/SKILL.md) y su [referencia de guías Qt](../emulators-documentation-authoring/references/qt-user-guide.md). Incorpora el uso de Qt a la guía de la máquina y conserva la referencia de parámetros y comandos.
- Documenta las funciones comunes de QtConsole y las particularidades de la máquina. Incluye modelos, entrada, periféricos, formatos, vídeo, sonido y depuración según corresponda. Usa capturas reales, ejemplos prácticos y tablas de equivalencia entre acciones gráficas y comandos.
- Contrasta la ayuda de arranque, local y remota con la implementación. Corrige las discrepancias dentro del alcance autorizado. Comprueba que `Help > User Guide` abre la guía correcta y que `Help > Command Reference` muestra la ayuda prevista.
- Si cambia QtConsole, identifica los emuladores que usan la función y revisa sus guías. Verifica la documentación antes de la distribución definitiva, salvo que el usuario indique otra secuencia o aplace esta etapa. Registra las comprobaciones pendientes.

## 4. Compilar y distribuir

Lee [proyecto, distribución y verificación](references/windows-deployment.md) al crear el proyecto, preparar `all.bat` o incluir la variante Qt en el instalador. Revisa las combinaciones Debug/Release y Win32/x64 declaradas en la solución. Distingue esas configuraciones del instalador de entrega, que corresponde únicamente al SDL seleccionado.

Incluye la variante en el setup existente de la máquina y en su carpeta bajo `emulators`. Copia `qt.conf` junto al ejecutable y coloca `platforms/qwindows.dll` en la ruta que resuelve esa configuración. Conserva las rutas relativas de ROM, ayuda y demás recursos. Para cambios de formateadores, usa `emulators-fmt-audit`.

Prueba el ejecutable desde su carpeta de distribución y comprueba los comportamientos propios de la máquina. Cierra la entrega al verificar que el instalador del SDL seleccionado incluye el runtime del mismo backend, kit y arquitectura y que la aplicación instalada funciona. Registra las comprobaciones realizadas y las pendientes para esa entrega.

Comprueba que el proyecto de Visual Studio, `all.bat` y los instaladores usan la misma guía canónica y que las copias distribuidas coinciden con el documento final verificado.
