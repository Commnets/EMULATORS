---
name: emulators-documentation-authoring
description: Crear, ampliar o actualizar documentación técnica de EMULATORS en formato DOCX usando la plantilla oficial del repositorio, con portada parametrizada, índice, prólogo, capítulos de contenido, anexos, listas de ilustraciones y ecuaciones, marca de agua del autor y pie Página X | Y. Usar cuando Codex deba documentar subsistemas, arquitecturas, dispositivos, modelos, herramientas, compilación, uso, pruebas o cualquier otro aspecto del emulador y el resultado deba conservar la identidad visual de docs/UserGuide.docx.
---

# Documentación de EMULATORS

Crear documentos DOCX técnicamente rigurosos a partir de la plantilla incluida. Mantener `assets/emulators-documentation-template.docx` como autoridad visual y no modificarla directamente.

## Higiene del repositorio

- Reservar `docs/` exclusivamente para entregables finales y colocarlos en el subdirectorio propio del emulador o tema. No guardar allí fuentes estructuradas, generadores, scripts, estados, cachés ni material de control de calidad.
- Mantener `Configure.docx` en la raíz del repositorio por decisión expresa del usuario: es la guía general de instalación, configuración y primer arranque. Esta ubicación es una excepción a la organización de entregables bajo `docs/`.
- Los planes, especificaciones de trabajo, contratos, workbooks, matrices y demás soporte para generar código no son entregables documentales: guardarlos bajo una jerarquía descriptiva en `.codex/work/`, conforme a `.codex/skills/emulators-new-machine/references/workspace-artifacts.md`.
- Guardar recursos mantenidos por Codex bajo una jerarquía descriptiva en `.codex/`. Para una familia documental, separar como mínimo `sources/`, `scripts/` y `state/` cuando existan esos tipos de recurso.
- Crear cualquier material temporal bajo `.codex/tmp/<tarea>/`, nunca en `tmp/` o `temp/` en la raíz del repositorio. Eliminar el directorio de la tarea al finalizar una vez que los entregables hayan sido verificados.
- Antes de borrar material temporal, resolver y comprobar la ruta absoluta y limitar el borrado al directorio concreto de la tarea.

## Preparar el trabajo

1. Leer [references/template-contract.md](references/template-contract.md) por completo.
2. Cargar el runtime de dependencias del workspace y usar su Python para todo el trabajo DOCX.
3. Reunir título, subtítulo, autor, año, audiencia, alcance y fuentes. Inferir título y subtítulo cuando la petición los haga evidentes. Usar el año natural actual y `Ignacio Cea Forniés` como autor predeterminado salvo indicación contraria.
4. Preguntar únicamente cuando una decisión ausente cambie de forma material el alcance, la autoría, el nivel técnico o la organización del documento.
5. Inspeccionar el código, pruebas y documentación del repositorio que sostengan cada afirmación. Activar además el skill de auditoría específico del sistema o dispositivo cuando exista.

## Crear el documento base

Ejecutar `scripts/start_document.py` sobre el asset canónico:

```powershell
& $PYTHON_BIN scripts/start_document.py `
  --title "Título" `
  --subtitle "Subtítulo" `
  --author "Nombre del autor" `
  --year 2026 `
  --out "C:\ruta\salida.docx"
```

No escribir sobre el asset ni sobre `docs/UserGuide.docx`. Trabajar siempre en la copia generada.

## Redactar y maquetar

1. Sustituir los marcadores del prólogo, del primer bloque de contenido y de los anexos. Eliminar todo marcador no utilizado.
2. Crear tantos bloques de contenido como requiera el tema, entre Prólogo y Anexos.
3. Aplicar estilos Word reales: `Title` para capítulos principales y `Heading 1` a `Heading 3` para su jerarquía interna. No simular títulos con formato directo.
4. Mantener A4, márgenes, tipografía, colores, portada, marca de agua y pie del asset. Conservar el símbolo ARGOS de la portada y del lado izquierdo del pie; no reconstruir la portada ni los encabezados.
5. Añadir ilustraciones y ecuaciones cerca de su primera explicación. Usar leyendas Word con las etiquetas exactas `Ilustración` y `Ecuación`, campos `SEQ` y referencias `REF` cuando proceda.
6. Mantener Anexos, Ilustraciones y Ecuaciones al final y en ese orden. Conservar sus campos de lista aunque una lista quede vacía.
7. Evitar afirmaciones no verificadas. Distinguir claramente comportamiento implementado, comportamiento previsto, limitaciones y aproximaciones de emulación.
8. Localizar los rótulos fijos de estructura, leyendas y pie al idioma solicitado para el documento, conservando los campos, estilos, posiciones y orden de la plantilla. Por ejemplo, en inglés usar `Contents`, `Foreword`, `Appendices`, `Illustrations`, `Equations` y `Page X | Y`.
9. Separar visualmente las entradas repetitivas de referencia. En guías de comandos, parámetros u otros catálogos, aplicar al encabezado de cada entrada al menos 14 pt de espacio anterior, sin insertar párrafos vacíos.
10. Impedir títulos huérfanos. Aplicar `keep with next` (`w:keepNext`) a `Title`, `Heading 1`, `Heading 2`, `Heading 3` y a cualquier otro estilo de título utilizado, de modo que ningún título termine una página sin al menos el primer párrafo que le sigue. Si hay varios títulos consecutivos, mantener unida toda la cadena hasta el primer párrafo de contenido.
11. Después de una tabla o de un bloque de código, insertar una única línea en blanco mediante un párrafo vacío de estilo `Normal` cuando el siguiente párrafo de contenido sea texto normal. No añadir esa línea cuando el siguiente párrafo sea un título. No duplicar una línea en blanco ya existente ni conservar el formato de código en el párrafo separador.

## Mantener guías ligadas al código

### Mantener Configure.docx

- Tratar `Configure.docx` como documentación mantenida del contrato de configuración del framework. Todo cambio persistente que altere cómo se instala, configura, compila, valida, ejecuta por primera vez o distribuye EMULATORS debe actualizar las instrucciones afectadas en este documento en el mismo cambio. Esto incluye herramientas y SDK, versiones y preparación de dependencias, variables de entorno, estructura de directorios, proyectos y dependencias de solución, includes y macros, enlace y nombres Debug/Release, plataformas, validaciones, recursos y ROM, directorio de trabajo, DLL e instaladores.
- Revisar especialmente cambios en `Directory.Build.props`, `Directory.Build.targets`, `build/*.props`, `build/*.targets`, `.vcxproj`, `.sln`, cabeceras selectoras SDL, `CORE/incs.hpp`, `all.bat`, scripts de instalación y `setups/*.iss` o sus subdirectorios. La lista es orientativa: el criterio es si cambian los pasos que debe seguir una persona para configurar o usar el framework.
- Actualizar primero la fuente mantenida `.codex/documentation/configure/sources/guide.md` y después regenerar `Configure.docx` con los helpers de `.codex/documentation/configure/scripts/`, adaptándolos cuando sea necesario. Actualizar campos en Word, validar y revisar visualmente todas las páginas según este skill; renovar la evidencia en `.codex/documentation/configure/state/` solo después de verificar el resultado actual. No asumir un número fijo de páginas ni reutilizar una verificación anterior como prueba del documento regenerado.
- Conservar el inglés, la plantilla oficial, el logo ARGOS, el índice y los campos de paginación. Mantener el enlace de entrada en `README.md` y `docs/SDLConfiguration.md` como referencia breve a la guía principal; no crear una segunda guía de configuración divergente.
- Reflejar las decisiones vigentes del usuario, incluidas la gestión manual de DLL e instaladores y la limpieza/recompilación completa al cambiar de SDL con directorios compartidos. Si un cambio modifica esas decisiones, actualizar su descripción; no introducir automatizaciones o reorganizaciones solo para facilitar la documentación.
- Distinguir configuración declarada, soporte implementado y comprobaciones realmente ejecutadas. Una validación de rutas no acredita compilación, compatibilidad binaria ni primer arranque. No presentar SDL3 como funcional hasta que la migración y su verificación lo sustenten.
- No regenerar por una compilación rutinaria o una selección temporal de parámetros que no altere el contrato documentado. Respetar las restricciones expresas de la tarea; una petición de análisis sin modificaciones no autoriza editar la guía.

### Mantener las guías de los emuladores

- Tratar `docs/C64Data/C64Emulator_UserGuide.docx`, `docs/VIC20Data/VIC20Emulator_UserGuide.docx`, `docs/C264Data/C264Emulator_UserGuide.docx`, `docs/ZX81Data/ZX81Emulator_UserGuide.docx`, `docs/ZXSpectrumData/ZXSpectrumEmulator_UserGuide.docx` y `docs/MSXData/MSXEmulator_UserGuide.docx` como artefactos mantenidos. Ante cualquier cambio visible para el usuario, revisar las guías de las máquinas afectadas y actualizar en el mismo cambio los apartados que hayan quedado incompletos o incorrectos, salvo aplazamiento expreso del usuario.
- Incluir en esa revisión los parámetros de arranque, modelos, configuraciones de memoria, comandos, alias, sintaxis, parámetros y resultados, periféricos, formatos de fichero, interfaces gráficas, menús, diálogos, teclado, ratón, joysticks, ejecución, vídeo, sonido y depuración. Los cambios internos que conserven el comportamiento documentado no requieren regenerar las guías.
- Para parámetros de arranque, recorrer el punto de entrada del ejecutable y toda la jerarquía de la clase `Emulator`; no confiar únicamente en el texto breve de ayuda de `main`.
- Para comandos, auditar `LocalConsole` y toda la cadena de responsabilidad específica. En Commodore: `C64::CommandBuilder`, `VIC20::CommandBuilder` o `C264::CommandBuilder` -> `COMMODORE::CommandBuilder` -> `MCHEmul::StandardCommandBuilder`. En ZX80/ZX81: `ZX81::CommandBuilder` -> `SINCLAIR::CommandBuilder` -> `MCHEmul::StandardCommandBuilder`. En ZX Spectrum: `ZXSPECTRUM::CommandBuilder` -> `SINCLAIR::CommandBuilder` -> `MCHEmul::StandardCommandBuilder`. En MSX, auditar la cadena efectiva construida por los puntos de entrada: `MSX::CommandBuilder` -> `MCHEmul::StandardCommandBuilder` -> `MCHEmul::StandardCommandBuilder`; la duplicación actual no añade órdenes distintas, pero forma parte del código que debe revisarse. Indicar expresamente qué órdenes son exclusivas de la consola local y cuáles admite el canal remoto de la versión sin consola.
- Si cambia el contrato `InfoStructure` o la salida de un comando, mantener también los `.fmt` canónicos bajo `projects` mediante `emulators-fmt-audit`.
- Mantener la coherencia entre la guía, la ayuda de arranque `/h`, las ayudas locales y remotas `.hlp` y los formateadores `.fmt`. Contrastar las entradas afectadas con el registro del comando, `canBeExecuted()` y `executeImpl()`. Revisar alias, valores predeterminados, parámetros opcionales, restricciones, efectos y resultados visibles.
- Distinguir las acciones disponibles desde Qt, la consola local, el canal remoto y la propia máquina emulada. Identificar las funciones incompletas y verificar los nombres, extensiones y parámetros de los ejemplos.

- Revisar también `README.md` cuando se incorpore una máquina, interfaz, configuración o función destacada, o cambie una opción de arranque, una tecla o una ruta citada en la portada. Actualizar solo las secciones afectadas en inglés y HTML compatible con GitHub. Contrastar ejemplos y teclas con el código y las guías canónicas. Usar capturas reales con texto alternativo y comprobar los enlaces relativos, las anclas, las mayúsculas de las rutas y la disponibilidad de los recursos en Git. Mantener el detalle técnico en las guías enlazadas.

### Comprobar la cobertura por ejecutable

- Construir una matriz de opciones a partir de cada punto de entrada y de sus clases base. Separar el emulador sin consola, la consola local, la interfaz Qt y el cliente remoto. Contrastar el significado de cada letra, sus valores predeterminados y el tratamiento efectivo de `/h`. En cada capítulo de parámetros incluir una entrada propia por opción aplicable, aunque ya figure en otro capítulo, ejemplo o anexo.
- Para un monitor remoto específico, documentar ambos ejecutables, directorios de trabajo, orden de arranque, dirección, puertos de destino y respuesta, valores por defecto y un ejemplo con puertos personalizados. Distinguir las opciones homónimas del cliente y del servidor. Indicar qué órdenes se atienden localmente y cuáles se envían a la máquina.
- Recorrer las inclusiones de cada ayuda local y remota desde sus originales en `projects/`. Comparar los nombres únicos con los encabezados de la referencia de comandos y la disponibilidad indicada en la guía. Revisar diferencias, alias y órdenes específicas contra los constructores efectivos. La coincidencia de nombres no acredita la sintaxis ni el funcionamiento.
- Cuando un proyecto vacío, experimental o incompleto pase a estar operativo, revisar también `Configure.docx` y su fuente mantenida. Verificar el enlace de bibliotecas, perfiles SDL, configuraciones, directorio de trabajo y distribución reales.

### Mantener la documentación de las interfaces Qt

- Cuando exista una variante `EmulatorQt`, aplicar [la referencia de guías Qt](references/qt-user-guide.md). Usar `docs/MSXData/MSXEmulator_UserGuide.docx` como ejemplo de organización funcional. La plantilla oficial sigue siendo la autoridad visual.
- Mantener una única guía canónica por familia en su subdirectorio de `docs/`. Explicar en ella tanto las operaciones comunes de QtConsole como las particularidades de la máquina para que pueda consultarse de forma autónoma.
- Si cambia QtConsole, identificar qué emuladores utilizan realmente la función y revisar solo sus guías. Para una ventana específica, limitar la revisión a esa familia, salvo que cambie también un comportamiento compartido.
- Revisar las capturas cuando cambien los controles, sus nombres, su disposición o el comportamiento representado. Usar imágenes reales de la aplicación correspondiente.
- Comprobar que el proyecto, `Help > User Guide`, la distribución y los instaladores utilizan la guía canónica. Contrastar las copias con el documento verificado al publicar.
- Respetar el alcance indicado por el usuario, incluidas las restricciones de edición, compilación, ejecución, pruebas y publicación. Si aplaza la documentación o alguna comprobación, registrar qué queda pendiente para la etapa acordada.

### Mantener las guías de ficheros DEBUG

- Tratar `docs/C64Data/C64_DEBUG_File_Format.docx`, `docs/VIC20Data/VIC20_DEBUG_File_Format.docx`, `docs/C264Data/C264_DEBUG_File_Format.docx`, `docs/ZX81Data/ZX80_ZX81_DEBUG_File_Format.docx`, `docs/ZXSpectrumData/ZXSpectrum_DEBUG_File_Format.docx` y `docs/MSXData/MSX_DEBUG_File_Format.docx` como artefactos generados y mantenidos.
- Antes de regenerar, determinar el conjunto exacto de emuladores afectados a partir de las clases y productores modificados y de sus consumidores reales. Una clase exclusiva de C64, como VIC-II, solo autoriza actualizar la fuente y el DOCX de C64. Una clase compartida por un subconjunto de máquinas solo afecta a ese subconjunto. Regenerar los seis documentos únicamente cuando cambie una definición, productor, plantilla o infraestructura común que altere realmente el DEBUG de las seis familias.
- Todo cambio que añada, elimine, renombre, reordene o altere una cabecera, campo, evento, unidad, temporización o condición de emisión del fichero DEBUG debe actualizar `.codex/documentation/debug-files/sources/debug-common.yaml` o las fuentes específicas del conjunto afectado y regenerar exclusivamente sus DOCX mediante `.codex/documentation/debug-files/scripts/generate_debug_docs.py --machine <id>`. Repetir `--machine` cuando haya varios afectados; no omitirlo salvo que el conjunto calculado incluya las seis máquinas.
- Limitar al mismo conjunto la actualización de campos, la normalización, la exportación PDF y la revisión visual. No usar un helper masivo si toca documentos ajenos al conjunto afectado; seleccionar los DOCX individualmente o adaptar primero el helper para aceptar esa selección.
- La detección conservadora de fuentes vigiladas y el estado global de sincronización sirven como aviso de revisión, no como autorización para reescribir documentación no afectada. Si el generador o el finalizador exige regeneración global para actualizar su estado, corregir o ampliar esa herramienta antes de continuar; no modificar los otros DOCX como atajo.
- Considerar productores tanto los métodos `debug...` como las llamadas `writeCompleteLine`, `writeLineData`, `writeSimpleLine`, las escrituras directas mediante `_deepDebugFile`, la propagación `setDeepDebugFile` y la selección `activateDeepDebug`.
- Ejecutar `.codex/documentation/debug-files/scripts/check_debug_docs.py` después de regenerar. Su estado es conservador: cualquier cambio en un fichero C++ vigilado obliga a revisar la documentación, aunque finalmente no altere el formato ni amplíe el conjunto de documentos afectados.

## Actualizar campos y verificar

1. Actualizar todos los campos en Microsoft Word para regenerar índice, listas, referencias, `PAGE` y `NUMPAGES`. Si Word no está disponible, establecer `w:updateFields=true` y declarar la actualización diferida.
2. Ejecutar:

```powershell
& $PYTHON_BIN scripts/validate_document.py "C:\ruta\salida.docx"
```

3. Usar el skill `documents` para renderizar el DOCX y revisar todas las páginas al 100 %. Si LibreOffice no está disponible y Word sí, exportar a PDF con Word y rasterizar el PDF para la revisión.
4. Corregir y repetir la actualización de campos, validación estructural y revisión visual hasta que no haya marcadores, errores de campo, recortes, solapamientos ni páginas en blanco accidentales.
5. Durante la revisión visual, comprobar expresamente que todos los títulos conservan debajo al menos su primer párrafo, que los encabezados de entradas repetitivas mantienen la separación anterior establecida y que las tablas y bloques de código quedan separados del texto normal siguiente por una única línea en blanco de estilo `Normal`, sin añadirla ante títulos.
6. Entregar solo el DOCX final, salvo que el usuario pida también PDF u otros artefactos.

## Recursos

- `assets/emulators-documentation-template.docx`: plantilla canónica derivada de `docs/UserGuide.docx`.
- `scripts/start_document.py`: crea una copia y parametriza portada, metadatos, año y marca de agua.
- `scripts/validate_document.py`: comprueba estructura, campos, pie, marca de agua y marcadores pendientes.
- `references/template-contract.md`: contrato detallado de estructura, estilos y criterios de aceptación.
