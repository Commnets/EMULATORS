# Criterios editoriales

Escribir en inglés técnico claro, con ortografía británica coherente y nombres originales de API. Dirigirse a programadores C++, desarrolladores de emuladores y mantenedores. Enseñar a comprender el diseño, seguir una operación y extender la máquina. Explicar el motivo, el coste y los límites de cada decisión. Conservar también las decisiones reconsideradas cuando exista evidencia histórica. Evitar atribuir intenciones o recuerdos al autor sin su testimonio.

## Narrativa

Usar el Commodore 64 como ejemplo principal. Contrastar con ZX Spectrum y MSX para iluminar diferencias. Recurrir a ZX80/81, VIC-20 y C264 al explicar especialización y reutilización.

Abrir *The Journey of a Single Byte* con este Example Program para el C64 con I/O visible y un color inicial distinto.

```asm
    LDA #$02
    STA $D020
```

Seguir el valor desde ensamblador y bytes hasta CPU, vista de memoria, selección de I/O, registro del VIC-II, raster, memoria de pantalla y presentación. Volver al ejemplo en los capítulos 5, 14–16, 19–22, 26, 29–31, 42, 43 y 45. Explicar cuándo se observa el cambio, con condiciones y trazas comprobadas. Distinguir recorrido conceptual y orden efectivo de llamadas.

Preparar progresivamente el ordenador ficticio del capítulo 50 con CPU existente, RAM, ROM, vídeo simple, teclado y temporizador. Documentar sus decisiones y mapa en una única fuente compartida. Reutilizar los fragmentos previos hasta ejecutar y probar el primer programa. Identificar siempre el diseño didáctico.

## Anatomía flexible de un capítulo

Conservar los temas y números del índice. Integrar esta secuencia dentro de ellos según convenga, sin imponer epígrafes adicionales.

1. The Hardware Problem — partir de un comportamiento observable.
2. The Design Challenge — concretar restricciones y requisitos de reutilización.
3. The Architectural Solution — mostrar responsabilidades y relaciones con UML.
4. Exploring the Implementation — explicar fragmentos seleccionados.
5. Following an Operation — recorrer una operación y su orden temporal.
6. A Real Computer Example — situarla en una máquina y modelo concretos.
7. Alternative Implementations — comparar soluciones bajo los mismos criterios.
8. Design Considerations — explicar costes, límites y decisiones.
9. Common Mistakes — mostrar fallos, síntomas y diagnóstico.
10. Chapter Summary — sintetizar lo aprendido.
11. Further Reading and Experiments — proponer una prueba reproducible y qué observar.

Usar recuadros selectivos con estilo coherente. *Inside the Hardware* explica el circuito y *Inside the Framework* su representación. *Design Decision* justifica una elección. *Under the Microscope* profundiza en un mecanismo. *Timing Matters* muestra un efecto temporal. *From the Debugger* comenta una traza real. *Lessons Learned* recoge una corrección documentada. *Performance Notes* analiza costes. *Beyond the Framework* presenta alternativas. *Try It Yourself* plantea un experimento.

## Figuras y listados

- Elegir UML de paquetes o componentes para dependencias, clases para contratos, objetos para una máquina concreta, secuencia para interacciones, actividad para algoritmos, estados para chips y tiempo para sincronización. Complementar con bloques de hardware, mapas de memoria, registros por bits, flujos de datos y formas de onda.
- Partir de una vista conceptual y ampliar detalles. Por ejemplo, representar primero las capas del framework y después seguir PhysicalStorage, PhysicalStorageSubset, MemoryView y Memory. Verificar dirección, propiedad, cardinalidad y herencia antes de dibujarlas. Declarar simplificaciones. En cronogramas indicar modelo, unidades, origen y fase.
- Mantener fuente editable por figura, exportar con nitidez y embeber en Word cerca de su explicación. Añadir leyenda en inglés, texto alternativo y referencia desde la prosa. Comprobar contraste y legibilidad a tamaño de impresión. Evitar depender solo del color.
- **Source Code** reproduce literalmente fragmentos cortos con ruta relativa, símbolo y revisión. Señalar omisiones fuera del fragmento. **Simplified Implementation** declara lo omitido o adaptado. **Example Program** identifica código didáctico, requisitos y resultado esperado. Diferenciar visualmente las tres etiquetas y usar texto monoespaciado editable. Verificar compilación o ejecución cuando proceda y declarar lo no probado.
- Para el capítulo 10 localizar en src/CORE/Computer.cpp las llamadas a executeNextCycle y simulate de chips y dispositivos. Mostrar su contexto, condiciones y cronograma sin concatenar líneas distantes como si fueran consecutivas.

## Evidencia y extensión

Distinguir hardware documentado, comportamiento implementado, observación experimental, hipótesis y mejora futura. En los capítulos 51–54 documentar escenario, versión, entradas, referencia, primera divergencia, causa, corrección y regresión cuando se conozcan. Los títulos del capítulo 53 son candidatos que requieren evidencia. Nunca inventar trazas, resultados, benchmarks ni sesiones de depuración.

Orientación de alcance para el conjunto completo: 750–900 páginas, 200–300 ilustraciones y 150–250 fragmentos de código. Son estimaciones, sin cuotas por capítulo. Priorizar explicaciones útiles y evitar repetir material de referencia.
