---
name: emulators-architecture-book
description: Escribir, ilustrar, revisar y mantener por entregas The Architecture of EMULATORS, el libro en inglés sobre la arquitectura del framework C++ en Word con plantilla ARGOS. Usar al continuar el libro, preparar capítulos o apéndices, actualizar su índice, UML, ejemplos, trazas o regenerar el manuscrito.
---

# The Architecture of EMULATORS

Conservar título, subtítulo, autor y estructura de [índice editorial](references/outline.md). Consultar la parte relevante y las [pautas de escritura](references/editorial.md). Aplicar el skill hermano `emulators-documentation-authoring` y su `references/template-contract.md` para Word. Resolver las rutas de plantilla y scripts desde ese skill. Las rutas que empiezan por docs o .codex son relativas a la raíz del repositorio.

## Retomar una entrega

1. Distinguir planificación, redacción, revisión y publicación. Si se pide solo el plan, responder sin regenerar el libro. Para escribir, localizar primero el manuscrito, sus fuentes, generador y estado existentes. Continuar el trabajo encontrado sin crear una segunda versión independiente.
2. En la primera entrega usar por defecto `.codex/documentation/architecture-book/` con `sources/` por capítulo y recursos editables, `scripts/` para generación y `state/` para seguimiento. Reservar `docs/Architecture/The_Architecture_of_EMULATORS.docx` para el Word acumulativo. Mantener temporales en `.codex/tmp/` según la guía común. No tocar el código del emulador al escribir.
3. Mantener en `state/progress.md` una fila por unidad trabajada con ID estable, estado, fuente, revisión del código consultada, evidencias, figuras y listados relacionados, dudas y siguiente paso. Distinguir planificado, borrador, revisado e incluido en Word. Registrar aprobación solo cuando sea explícita. Guardar la huella SHA-256 del DOCX publicado.
4. Si el Word ha cambiado fuera del generador o falta la huella, comparar con las fuentes e integrar ediciones manuales, comentarios y revisiones antes de sustituirlo. Ante conflictos irresolubles conservar el original y preparar una copia de revisión. Si solo existe Word, trabajar en una copia que preserve sus elementos.
5. Respetar el alcance pedido. Para «continúa», retomar primero la unidad en curso. Sin otra indicación empezar por *The Journey of a Single Byte*, seguir por 4, 8, 10, 13–17 y 18, después completar los huecos en orden editorial. Reservar el prólogo personal para cuando haya material del autor. El orden de escritura no cambia la numeración ni el orden de lectura.
6. Verificar cada cambio con código y pruebas del proyecto, documentación primaria y trazas disponibles. Usar la auditoría específica de la máquina o chip cuando corresponda. Al cambiar una interfaz, revisar los capítulos, diagramas, listados, glosario y referencias afectados. Si cambia el plan por petición del autor, actualizar también el índice editorial y la correspondencia de IDs.

## Componer y comprobar Word

- Crear la base una sola vez con `scripts/start_document.py` y `assets/emulators-documentation-template.docx` del skill común. Conservar ARGOS, A4, tipografías, colores, marca de agua, portada sin número y pie interior `Page X | Y` con campos. Mantener el año de edición salvo indicación del autor.
- Ordenar portada, Contents, Foreword, ensayo inicial, partes y capítulos, epílogo, Appendices y listas finales del índice editorial. Conservar bloques obligatorios de plantilla aun sin contenido, sin inventar texto personal. Incorporar solo unidades redactadas. Evitar páginas de capítulos futuros, marcadores provisionales e índices manuales.
- Distinguir las partes con un estilo derivado de Title incluido en el TOC. Usar Title para capítulos y bloques principales, Heading 1–3 para secciones. Mantener IDs de capítulo aunque falten capítulos anteriores. Evitar títulos huérfanos. Aplicar las reglas de separación de tablas y código del contrato.
- Numerar Figure, Equation, Table y Listing con campos SEQ independientes, marcadores estables y REF. Generar listas por etiqueta, índice temático con XE e INDEX y Contents con TOC. Evitar referencias a destinos aún ausentes. Actualizar campos, repaginar y comprobar de nuevo en Word.
- Generar en copia de trabajo, ejecutar `scripts/validate_document.py` del skill común, renderizar con el skill documents y revisar todas las páginas al 100 %. Verificar también inglés, legibilidad de UML, código sin cortes, destinos de referencias, numeración, índices, duplicados y conservación del contenido anterior. Corregir antes de reemplazar la entrega anterior. Si falta Word seguir el procedimiento diferido del contrato común y declarar las comprobaciones pendientes.
- Actualizar el estado tras cada entrega. Informar de lo incorporado, verificaciones y pendientes. Entregar el enlace al DOCX cuando proceda.

## Separatas y comienzos de capítulo

- Al incorporar la primera unidad de cada parte, insertar una única separata de página completa antes de sus capítulos. Escribir «Part X» con el número romano correspondiente en grande y, justo debajo, el título inglés de la parte en un cuerpo menor. Alinear ambas líneas al margen derecho del área de texto. Mantener el pie, marca de agua y colores ARGOS. No incluir prosa ni empezar el capítulo en esa hoja.
- Aplicar salto de página anterior a cada separata y a cada capítulo mediante propiedades de párrafo. Mantener las dos líneas juntas, sin encadenar la segunda al capítulo. No apilar saltos ni exigir página impar. Comprobar en el render una página por separata, una sola entrada de índice por parte y el arranque en página nueva de todos los capítulos.
- La introducción precede a Part I. En entregas parciales limitadas a unidades concretas conservar la plantilla base completa y publicar solo los bloques pedidos, sin separatas vacías ni listas sin material. Comprobar por separado las ausencias intencionadas del contrato completo.
