# The Architecture of EMULATORS

| ID | Estado | Fuente | Revisión | Evidencia y recursos | Pendiente |
|---|---|---|---|---|---|
| cover | Incluido en Word | sources/base.docx | 5e66b4a3 | ARGOS 2026 | Mantener edición |
| contents | Incluido en Word | scripts/build.py | 5e66b4a3 | TOC con 62 entradas | Actualizar al ampliar |
| intro | Incluido en Word | sources/journey.txt | 5e66b4a3 | Listados 1–3 e ilustración 1 | Experimento propuesto sin ejecutar. |
| part-I | Incluido en Word | scripts/build.py | 5e66b4a3 | Separata página 5, entrada única | Conservar al ampliar |
| ch01 | Incluido en Word | sources/chapter-01.txt | 5e66b4a3 | Apartados 1.1–1.9, ilustración 2, tablas 1–2, listados 4–5 | Experimentos propuestos sin ejecutar. Continuado en ch02 |
| ch02 | Incluido en Word | sources/chapter-02.txt | 5e66b4a3 | Apartados 2.1–2.9, ilustraciones 3–5, tablas 3–5 y listados 6–8 | Pruebas leídas sin ejecutar. Continuado en ch03 |
| ch03 | Incluido en Word | sources/chapter-03.txt | 5e66b4a3 | Apartados 3.1–3.8, ilustraciones 6–7, tablas 6–8, listados 9–14 | Part I completa. Continuado en ch04 |
| part-II | Incluido en Word | scripts/build.py | 5e66b4a3 | Separata página 27, entrada única | Conservar al ampliar |
| ch04 | Incluido en Word | sources/chapter-04.txt | 5e66b4a3 | Apartados 4.1–4.11, ilustraciones 8–11, tablas 9–12 y listados 15–18 | Ejercicio sin ejecutar. Continuado en ch05 |
| ch05 | Incluido en Word | sources/chapter-05.txt | 5e66b4a3 | Apartados 5.1–5.10, ilustraciones 12–16, tablas 13–16 y listados 19–29 | Sin mediciones de rendimiento. Siguiente unidad capítulo 6 |

Entrega ch05. Base sources/through-ch04.docx, generador scripts/build.py, render scripts/render.ps1, validación scripts/check_ch05.py. Integrar la versión publicada al continuar. Comprobadas 46 páginas, 62 entradas del índice y contrato parcial. Comparación a 96 ppp con la entrega anterior y revisión del capítulo nuevo. Aviso RPC de cierre tras exportación.
Evidencias en include/CORE/UByte.hpp, UBytes.hpp, UInt.hpp, Address.hpp, DtMemoryBlock.hpp y src/CORE/UByte.cpp, UBytes.cpp, UInt.cpp. Prueba sources/chapter-05-probe.cpp compilada con MSVC Debug Win32 (x86), /std:c++20 /MDd /D_DEBUG /Od /Zi /EHsc, include y lib/x86/CORED.lib. Ejecución correcta. Resultados: $11 con dos bits activos, $D020 y $20D0, sumas 128/0/0 con C,V 01/10/11, BCD 42, desplazamiento $03 con acarreo, bloque de 5 bytes hasta $C005 exclusivo. Separador nulo en salida de Address. Sin cambios en CORE.

Entrega ch04. Base sources/through-ch03.docx, generador scripts/build.py, render scripts/render.ps1, validación scripts/check_ch04.py. Integrar la versión publicada al continuar. TOC 1 a 9 y 7 pt. Revisión de 37 páginas, 51 entradas del índice y contrato parcial. Comparación a 96 ppp con el Word anterior, sin desplazamientos fuera de la paginación. Aviso RPC de cierre tras exportar.
Evidencias en include/EMULATORS/Emulator.hpp 100–103, src/EMULATORS/Emulator.cpp 304–317 y 485–547, include/C64/C64Emulator.hpp 25 y 68–75, src/C64/C64.cpp 22–24 y 142–151, include/COMMODORE/Computer.hpp y Emulator.hpp, include/MSX/PSG.hpp y VDP.hpp, src/CONSOLE/LocalConsole.cpp 125, src/QTCONSOLE/QtMainWindow.cpp 313–324. Puntos de entrada de C64Emulator, C64EmulatorC, C64EmulatorQt y R64Console. Comparación estática de los proyectos EMULS, C64 y C64Emulator, sin compilación. El fallo de arranque de Qt es un supuesto didáctico.

Entrega ch03. Base sources/through-ch02.docx. Generador scripts/build.py, render scripts/render.ps1, validación scripts/check_ch03.py. Conservar cambios del Word publicado en la próxima entrega. Se ajustó el espaciado de toc 1 a 7 y 5 pt. Word exportó las 26 páginas antes del aviso RPC de cierre. Comparación a 96 ppp con la entrega anterior, diferencias en índice y total del pie exclusivamente. Validado el contrato parcial y las 38 entradas.
Evidencias en src/C64/CIA1.cpp 8 y 35–41, include/C64/CIA2.hpp 27–37, src/C64/Memory.cpp 486–489, include/CORE/Chip.hpp 80, src/CORE/Computer.cpp 222–223 y 534–547, include/COMMODORE/CIA/CIA.hpp 26–91 y src/COMMODORE/CIA/CIA.cpp 66–102. Comparar src/MSX/MSX.cpp 11 con src/ZXSpectrum/ZXSpectrum.cpp 20 e include/ZXSpectrum/CZ80.hpp 24–37. Lectura estática de TESTCIA1IRQ.asm y TESTCIA2NMI.asm en emulators/C64Programs/Code/Tests. La lectura $DC0D en línea 27 del segundo programa merece seguimiento, sin afirmar fallo en ejecución.

Entrega ch02. Se conservó como base el Word guardado por el usuario en sources/through-ch01.docx. scripts/build_ch01.py conserva el generador histórico. Para esta entrega usar scripts/build.py, scripts/render.ps1 y scripts/check_ch02.py. Integrar la versión publicada antes de continuar con el próximo capítulo.
Evidencias en src/COMMODORE/CIA/CIA.cpp 66–159, CIARegisters.cpp 120–133, 236–251, 321–332 y 392–401, CIATimer.cpp 40–87 y 137–161, include/COMMODORE/CIA/CIATimer.hpp 135–144, include/CORE/Pulse.hpp y Wire.hpp, emulators/C64Programs/Code/Tests/TESTCIA1TIMERCNT.asm y TESTCIA1TIMERLATCH.asm.
Revisión de 19 páginas exportadas en Word, 29 entradas de índice, comparación de prosa y tablas previas, campos y estructura parcial validados. Aviso RPC de cierre posterior a exportación.

Evidencia de ch01: src/CORE/Computer.cpp 492 y 536, include/F6500/Instructions.hpp 1365, 1665 y 2270, src/C64/Memory.cpp 480–487, src/COMMODORE/CIA/CIARegisters.cpp 392 y 495, include/COMMODORE/CIA/CIATimer.hpp 122–126, emulators/C64Programs/Code/Tests/TESTCIA1IRQ.asm y evidencias de la introducción.
Revisión de 12 páginas en Word. Aviso RPC tras exportar, comprobados los archivos. scripts/check_ch01.py verifica esta entrega, valida el contrato parcial y conserva el índice con 19 entradas.

Evidencia de intro: include/F6500/Instructions.hpp 1365 y 2270, src/C64/Memory.cpp 480–481, src/COMMODORE/VICII/VICIIRegisters.cpp 273–275, include/COMMODORE/VICII/VICII.hpp 1407, src/COMMODORE/VICII/VICII.cpp 1444–1475.
Word exportó cinco páginas revisadas. Aviso RPC al cerrar después de exportar. Prueba separada de Part X y capítulos 46 y 47 en páginas independientes. Foreword, Appendices y listas finales diferidos por alcance.

Desde la raíz, usar Python del runtime con scripts/build.py <temporal>/book.docx y scripts/render.ps1 <temporal> de esta familia. Para prueba adicional generar proof.docx con --proof y pasar -Proof al render. scripts/check_opening.py <temporal> valida solo la primera entrega y restaura updateFields en checked.docx. Al ampliar, actualizar validación y conservar las ediciones del usuario antes de publicar.
SHA-256 9207DD05CAF776E81E3EF147D7011A01209854C69446549273B7D1B66598E1F6





