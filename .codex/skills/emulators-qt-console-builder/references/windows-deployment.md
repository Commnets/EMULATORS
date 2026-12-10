# Proyecto, distribución y verificación de una consola Qt

Resuelve las rutas de los ejemplos desde la raíz de EMULATORS. Los archivos del C64 sirven para localizar las integraciones existentes. Verifica los equivalentes de la máquina solicitada.

## Proyecto de Visual Studio

- Usa `emulators/C64EmulatorQt/C64EmulatorQt.vcxproj` y su `.filters` como referencia para los elementos de compilación y recursos. Añade el nuevo proyecto a `Emulators.sln` y comprueba el mapeo de `x86` en la solución a `Win32` en el proyecto. Revisa las entradas de configuración y las casillas de compilación de la variante según la política de la solución.
- Enlaza `QtConsole` y las bibliotecas que usa la variante de consola de la máquina. Asegúrate de que la biblioteca se construye para la misma configuración y arquitectura antes de enlazar el ejecutable. En el C64 hay una referencia de proyecto y un destino de compilación para obtener la biblioteca incluso cuando la configuración de solución la excluye.
- Usa Qt VS Tools y los kits registrados que correspondan a cada plataforma. El C64 usa Qt 5.15.2 para Win32 y Qt 6.2.4 para x64. Trátalos como referencia y comprueba la instalación real. Conserva la selección SDL del framework mediante sus propiedades compartidas, las rutas de salida y los sufijos Debug/Release. Verifica también que las opciones de Qt/MSBuild sean compatibles con la codificación de las fuentes del proyecto. El proyecto C64 x64 excluye la opción de UTF-8 que añadiría Qt.
- Revisa el directorio de trabajo del depurador. Debe resolver los mismos recursos relativos que el ejecutable instalado. Para compilación y ejecución locales, sigue `emulators-windows-build-runtime`.

## Distribución e instalador

1. **Fuentes de los recursos.** Compara lo que carga el ejecutable autónomo con lo que copia el setup. Incluye ROM/BIOS, `.fmt` y `.hlp` de la máquina y de las capas que carga, `console.def` si corresponde, guía, iconos y archivos adicionales de los periféricos disponibles. Las plantillas PostScript del C64 son un ejemplo de dependencia de la impresora. Mantén como fuente los recursos canónicos y genera las copias con el proceso existente.
2. **Carpeta para ejecutar.** Añade en `all.bat` un bloque explícito, en la línea de los demás emuladores, que copie el ejecutable de distribución y sus recursos a `emulators/<Máquina>EmulatorQt`. El bloque `C64EmulatorQt files...` muestra la preparación de `bios`, `platforms` y la selección de DLL de SDL. Revisa también la copia del ejecutable a la carpeta de preparación de `setups`.
3. **Runtime de Qt.** Usa `commonlibs` como suministro compartido cuando así lo haga la distribución. Comprueba las DLL Qt Core, Gui y Widgets y el plugin `platforms/qwindows.dll` para la versión, arquitectura y modo del ejecutable. Añade las demás DLL de Qt, SDL, RakNet y del runtime de Visual C++ que use realmente el destino. Evita que la prueba dependa de DLL presentes sólo en el PATH del SDK.
4. **Configuración.** Usa `setups/C64/qt.conf` como referencia. Allí `Prefix=.` y `Plugins=.` resuelven `platforms/qwindows.dll` al lado del ejecutable. Copia el `qt.conf` de la máquina junto al `.exe` tanto en la carpeta de ejecución como al instalar. Mantén su procedencia explícita en el repositorio y comprueba la disposición final de archivos. `console.def` es un recurso independiente.
5. **Setup.** Añade la variante Qt al instalador de la propia máquina y a las variantes SDL que realmente mantiene. Comprueba `[Files]` para el ejecutable, `qt.conf`, el runtime de Qt y el plugin en su subcarpeta. Añade en `[Icons]` el acceso directo con `WorkingDir: "{app}"` si los recursos se resuelven desde allí. En el C64 se distribuye Win32 desde `commonlibs/Qt5Win32` en `setups/C64/C64SDL2.iss` y `setups/C64/C64SDL3.iss`, aunque Visual Studio también ofrece x64.

## Comprobaciones de entrega

- Comprueba que cada configuración de solución selecciona su proyecto, kit y bibliotecas correctos. Registra por separado qué configuraciones se han inspeccionado y cuáles se han compilado y ejecutado.
- Arranca con el runtime preparado, la BIOS de la máquina y el directorio de trabajo de distribución. Comprueba el icono del ejecutable y de la ventana, el tamaño inicial a DPI normal y escalado, el redimensionado y el cierre. Prueba el teclado y los controles de entrada que ofrezca la máquina.
- Ejecuta al menos una consulta específica, una acción que cambie estado si existe y una operación de medios si la máquina la admite. Comprueba About y la guía de usuario. Para señales o particularidades de hardware usa la auditoría correspondiente de EMULATORS.
- Verifica la lista real de archivos de instalación y ejecuta desde una instalación limpia cuando esté disponible. Comprueba que el setup seleccionado coincide con SDL y que el acceso directo encuentra sus recursos sin Visual Studio.
