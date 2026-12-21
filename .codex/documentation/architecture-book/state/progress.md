# The Architecture of EMULATORS

| ID | Estado | Fuente | Revisión | Evidencia y recursos | Pendiente |
|---|---|---|---|---|---|
| cover | Incluido en Word | sources/base.docx | 5e66b4a3 | ARGOS 2026 | Mantener edición |
| contents | Incluido en Word | scripts/build.py | 5e66b4a3 | TOC con 207 entradas | Actualizar al ampliar |
| intro | Incluido en Word | sources/journey.txt | 5e66b4a3 | Listados 1–3 e ilustración 1 | Experimento propuesto sin ejecutar. |
| part-I | Incluido en Word | scripts/build.py | 5e66b4a3 | Separata página 9, entrada única | Conservar al ampliar |
| ch01 | Incluido en Word | sources/chapter-01.txt | 5e66b4a3 | Apartados 1.1–1.9, ilustración 2, tablas 1–2, listados 4–5 | Experimentos propuestos sin ejecutar. Continuado en ch02 |
| ch02 | Incluido en Word | sources/chapter-02.txt | 5e66b4a3 | Apartados 2.1–2.9, ilustraciones 3–5, tablas 3–5 y listados 6–8 | Pruebas leídas sin ejecutar. Continuado en ch03 |
| ch03 | Incluido en Word | sources/chapter-03.txt | 5e66b4a3 | Apartados 3.1–3.8, ilustraciones 6–7, tablas 6–8, listados 9–14 | Part I completa. Continuado en ch04 |
| part-II | Incluido en Word | scripts/build.py | 5e66b4a3 | Separata página 30, entrada única | Conservar al ampliar |
| ch04 | Incluido en Word | sources/chapter-04.txt | 5e66b4a3 | Apartados 4.1–4.11, ilustraciones 8–11, tablas 9–12 y listados 15–18 | Ejercicio sin ejecutar. Continuado en ch05 |
| ch05 | Incluido en Word | sources/chapter-05.txt | 5e66b4a3 | Apartados 5.1–5.10, ilustraciones 12–16, tablas 13–16 y listados 19–29 | Sin mediciones de rendimiento. Continuado en ch06 |
| ch06 | Incluido en Word | sources/chapter-06.txt | 88f8864e | Apartados 6.1–6.9, ilustraciones 17–19, tablas 17–21 y listados 30–35 | Continuado en ch07 |
| ch07 | Incluido en Word | sources/chapter-07.txt | 88f8864e | Apartados 7.1–7.10, ilustraciones 20–22, tablas 22–25 y listados 36–44 | Continuado en ch08 |
| ch08 | Incluido en Word | sources/chapter-08.txt | 88f8864e | Apartados 8.1–8.11, ilustraciones 23–25, tablas 26–31 y listados 45–53 | Part II completa. Continuado en ch09 |
| part-III | Incluido en Word | scripts/build.py | 88f8864e | Separata página 73, entrada única | Conservar al ampliar |
| ch09 | Incluido en Word | sources/chapter-09.txt | 88f8864e | Apartados 9.1–9.8, ilustraciones 26–28, ecuación 1, tablas 32–36 y listados 54–60 | Continuado en ch10 |
| ch10 | Incluido en Word | sources/chapter-10.txt | 88f8864e | Apartados 10.1–10.10, ilustraciones 29–32, tablas 37–41 y listados 61–70 | Continuado en ch11 |
| ch11 | Incluido en Word | sources/chapter-11.txt | 88f8864e | Apartados 11.1–11.10, ilustraciones 33–36, tablas 42–46 y listados 71–80 | Continuado en ch12 |
| ch12 | Incluido en Word | sources/chapter-12.txt | 88f8864e | Apartados 12.1–12.8, ilustraciones 37–39, tablas 47–51 y listados 81–89 | Part III completa. Continuado en ch13 |
| part-IV | Incluido en Word | scripts/build.py | c606e4e2 | Separata página 109, entrada única | Conservar al ampliar |
| ch13 | Incluido en Word | sources/chapter-13.txt | c606e4e2 | Apartados 13.1–13.7, ilustraciones 40–42, tablas 52–55 y listados 90–97 | Continuado en ch14 |
| ch14 | Incluido en Word | sources/chapter-14.txt | c606e4e2 | Apartados 14.1–14.9, ilustraciones 43–46, tablas 56–59 y listados 98–109 | Continuado en ch15 |
| ch15 | Incluido en Word | sources/chapter-15.txt | c606e4e2 | Apartados 15.1–15.9, ilustraciones 47–49, tablas 60–64 y listados 110–121 | Continuado en ch16 |
| ch16 | Incluido en Word | sources/chapter-16.txt | c606e4e2 | Apartados 16.1–16.10, ilustraciones 50–53, tablas 65–70 y listados 122–131 | Continuado en ch17 |
| ch17 | Incluido en Word | sources/chapter-17.txt | c606e4e2 | Apartados 17.1–17.8, ilustraciones 54–56, tablas 71–75 y listados 132–141 | Part IV completa. Continuado en ch18 |
| part-V | Incluido en Word | scripts/build.py | c606e4e2 | Separata página 153, entrada única | Conservar al ampliar |
| ch18 | Incluido en Word | sources/chapter-18.txt | c606e4e2 | Apartados 18.1–18.9, ilustraciones 57–59, tablas 76–81 y listados 142–152 | Continuado en ch19 |
| ch19 | Incluido en Word | sources/chapter-19.txt | c606e4e2 | Apartados 19.1–19.10, ilustraciones 60–62, tablas 82–87 y listados 153–164 | Siguiente unidad capítulo 20 |

Entrega ch19. Base sources/through-ch18.docx, generador y figuras scripts/build.py, render scripts/render.ps1, validación scripts/check_ch19.py sobre probe.txt. 173 páginas físicas, índice de 207 entradas, contrato parcial. Comparación a 96 ppp con la entrega anterior, revisión del índice y páginas nuevas. Aviso RPC de cierre tras exportar.

Evidencias en include/CORE/Instruction.hpp, CPU.hpp, src/CORE/Instruction.cpp, CPU.cpp, include/F6500/Instructions.hpp, src/F6500/C6500.cpp, LDA.cpp, include/FZ80/Instruction.hpp y src/FZ80/CZ80.cpp. sources/chapter-19-probe.cpp compilado como en ch18 con cabeceras SDL3_ttf. Debug Win32 sobre RAM de prueba, sin VIC-II. Salidas en state/ch19-probe.txt y state/ch19-variant.txt. Variante con A5 en lugar de A7 y X esperado 00. Z80 contrastado en fuentes.

Entrega ch18. Base sources/through-ch17.docx, generador scripts/build.py, render scripts/render.ps1, validación scripts/check_ch18.py con traza principal y variante (probe.txt y alt.txt). 163 páginas físicas, índice de 196 entradas en cinco páginas y contrato parcial. Comparación a 96 ppp con desplazamiento de una página, sin diferencias en portada y cuerpo anterior, excluyendo pies. Revisión de páginas nuevas. Aviso RPC de cierre tras exportar.

Evidencias en include/CORE/CPUArchitecture.hpp, CPU.hpp, CPUTransaction.hpp, Instruction.hpp, src/CORE/CPU.cpp, include/F6500/C6500.hpp, C6510.hpp, Instructions.hpp, src/F6500/C6500.cpp, LDA.cpp y src/FZ80/CZ80.cpp. sources/chapter-18-probe.cpp compilado con MSVC x86 /std:c++20 /EHsc /MDd /D_DEBUG /Od /Zi /DMCHEMUL_SDL_VERSION=3, cabeceras SDL3, gfx, thirdparties y RakNet, F6500D, CORED, SDL3, SDL3_image y RakNet_VS2008_DLL_Debug_Win32 /link /OPT:REF. Salida en state/ch18-probe.txt y state/ch18-zero.txt. Variante sustituye 0x80 por 0x00 en operando y comprobaciones. C6510 sin contador de ticks sobre RAM de prueba, sin PLA, vídeo ni muestreo de bus por ciclo.

Entrega ch17. Base sources/through-ch16.docx, generador scripts/build.py, render scripts/render.ps1, validación scripts/check_ch17.py. 152 páginas físicas, índice de 185 entradas en cuatro páginas y contrato parcial. Comparación a 96 ppp sin diferencias en portada y cuerpo anterior, excluyendo pies. Revisión de páginas nuevas. Aviso RPC de cierre de Word tras exportar.

Evidencias en include/CORE/Stack.hpp, StackTypes.hpp, src/CORE/Stack.cpp y StackTypes.cpp, src/C64/Memory.cpp, src/ZXSpectrum/Memory.cpp, src/F6500/JUMPS.cpp, IRQInterrupt.cpp, include/FZ80/CALL.hpp y tests/TestZXSpectrumMemoryAccess. sources/chapter-17-probe.cpp compilado con MSVC x86 /std:c++20 /EHsc /MDd /D_DEBUG /Od /Zi /Iinclude lib/x86/CORED.lib /link /OPT:REF. Salida en state/ch17-probe.txt. Verificados los dos tipos de pila CORE, marcos anidados, cruce de página, desbordamiento, restauración y ejercicio de modificación de la dirección de retorno. Operaciones de pila directas sin ejecutar instrucciones ni simular tiempos de bus.

Entrega ch16. Base sources/through-ch15.docx, generador scripts/build.py, render scripts/render.ps1, validación scripts/check_ch16.py con comparación de tabla 70 y traza. 144 páginas físicas, índice de 176 entradas en cuatro páginas y contrato parcial. Comparación a 96 ppp sin diferencias en portada y cuerpo anterior, excluyendo pies. Revisión de páginas nuevas. Aviso RPC de cierre tras exportar.

Evidencias en src/C64/Memory.cpp, PLA.cpp, IO6510PortRegisters.cpp, CIA2Registers.cpp, Cartridge.cpp, C64.cpp, src/F6500/IO6510PortRegisters.cpp, src/ZXSpectrum/Memory.cpp y src/MSX/Memory.cpp y MSX.cpp. sources/chapter-16-probe.cpp compilado con MSVC x86 /std:c++20 /EHsc /MDd /D_DEBUG /Od /Zi /DMCHEMUL_SDL_VERSION=3, cabeceras SDL3, gfx, thirdparties y RakNet, C64D, F6500D, RESIDD, COMMODORED, CORED, SDL3, SDL3_image y RakNet_VS2008_DLL_Debug_Win32 /link /OPT:REF. Salida en state/ch16-probe.txt. BIOS inglesas de emulators/C64Commons. Ocho modos sin cartucho y DDR 2F/2B/2F comprobados, sin ejecutar CPU ni raster. Cartuchos, Spectrum y MSX examinados en fuentes.

Entrega ch15. Base sources/through-ch14.docx, generador scripts/build.py, render scripts/render.ps1, validación scripts/check_ch15.py. 134 páginas físicas, índice de 165 entradas en cuatro páginas y contrato parcial. Comparación a 96 ppp sin diferencias en portada y cuerpo anterior, excluyendo pies. Revisión de páginas nuevas. Aviso RPC de cierre tras exportar.

Evidencias en include/CORE/Memory.hpp, include/CORE/ChipRegisters.hpp, src/CORE/Memory.cpp, src/COMMODORE/VICII/VICIIRegisters.cpp, VICII.cpp y tests/TestVICIIStop/TestVICIIStop.cpp. sources/chapter-15-probe.cpp compilado con MSVC x86 /std:c++20 /EHsc /MDd /D_DEBUG /Od /Zi /DMCHEMUL_SDL_VERSION=3, cabeceras SDL3 y gfx, COMMODORED.lib y CORED.lib /link /OPT:REF. Salida en state/ch15-probe.txt. Variante readRegister falla en línea 27 como estaba previsto. Sin CPU ni raster en marcha. Seguimiento técnico de lastAccesses y desactivación del búfer en 15.7 y 15.5, sin modificar CORE.

Entrega ch14. Base sources/through-ch13.docx, generador scripts/build.py, render scripts/render.ps1, validación scripts/check_ch14.py. 125 páginas físicas y 155 entradas del índice en cuatro páginas. Comparación a 96 ppp con desplazamiento de una página en el cuerpo anterior, sin diferencias salvo pies. Revisión de páginas nuevas y contrato parcial. Aviso RPC al cerrar Word tras exportar.

Evidencias en include/CORE/Memory.hpp, src/CORE/Memory.cpp, src/C64/Memory.cpp y src/COMMODORE/VICII/VICIIRegisters.cpp. sources/chapter-14-probe.cpp compilado con MSVC x86 /std:c++20 /EHsc /MDd /D_DEBUG /Od /Zi /Iinclude lib/x86/CORED.lib /link /OPT:REF. Salida en state/ch14-probe.txt. Dos vistas, espejo, solapamiento, huecos y estado compartido comprobados. Variante de prioridad con clave 5 comprobada hasta primera lectura 00.

Entrega ch13. Base sources/through-ch12.docx, generador scripts/build.py, render scripts/render.ps1, validación scripts/check_ch13.py. Revisadas 115 páginas físicas, índice de 145 entradas y contrato parcial. Comparación a 96 ppp sin diferencias en portada y cuerpo anterior, excluyendo pies. Aviso RPC de cierre tras exportar. Siguiente entrega a partir del Word publicado.

Evidencias en include/CORE/Memory.hpp, src/CORE/Memory.cpp y src/C64/Memory.cpp. sources/chapter-13-probe.cpp compilado con MSVC x86 /std:c++20 /EHsc /MDd /D_DEBUG /Od /Zi /Iinclude lib/x86/CORED.lib /link /OPT:REF. Salida en state/ch13-probe.txt. Imagen de 5 bytes cargada en posición 3, rechazada en 4 sin cambios. saveFrom devolvió true pero escribió 4 bytes, falta D0. No se modificó CORE. Variante de posición 2 propuesta al lector.

Entrega ch12. Base sources/through-ch11.docx del Word vigente, generador scripts/build.py, render scripts/render.ps1, validación scripts/check_ch12.py. Revisadas 107 páginas físicas, índice de 136 entradas y contrato parcial. Comparación a 96 ppp sin diferencias en portada y cuerpo anterior, excluyendo pies. Aviso RPC al cerrar Word tras exportar. Siguiente entrega a partir del Word publicado.

Evidencias en include/CORE/Ticks.hpp, include/CORE/CPU.hpp y src/CORE/CPU.cpp, Computer.cpp y Clock.cpp. Fuentes contrastadas y ejemplos de ch10 y ch11. sources/chapter-12-probe.cpp compilado en MSVC x86 /std:c++20 /EHsc /MDd /D_DEBUG /Od /Zi con /Iinclude. Salida en state/ch12-bench.txt. Comprobación adicional fuera de las mediciones de cada lectura con 8 * block + 1 y variante del ejercicio con 8 * block + 2. Ambas correctas en 10.000 bloques por pasada.

Entrega ch11. Base sources/through-ch10.docx, generador scripts/build.py, render scripts/render.ps1, validación scripts/check_ch11.py. Integrar la versión publicada al continuar. Comprobadas 99 páginas, 127 entradas del índice y contrato parcial. Comparación a 96 ppp con la entrega anterior y revisión del capítulo nuevo. Aviso RPC de cierre tras exportación.
Evidencias en src/COMMODORE/VICII/VICII.cpp, include/COMMODORE/VICII/VICIIRegisters.hpp, src/COMMODORE/VICII/VICIIRegisters.cpp, src/COMMODORE/CIA/CIA.cpp, include/CORE/Ticks.hpp, src/F6500/C6500.cpp, include/F6500/C6500.hpp, src/F6500/Interrupt.cpp, IRQInterrupt.cpp y tests/TestZXSpectrumMemoryAccess. Prueba tests/TestVICIIStop/TestVICIIStop.cpp, binario exe/x86/TestVICIIStopD.exe Debug Win32 x86. General código 3 por aserción videoMatrixLineIndex tras casos de predicción correctos y discrepancia $D012. --members-raster-stabilizer código 1. Inicio PAL 50:60 da $33 y 51:3 frente a $32 y 51:4. Registros state/ch11-vicii.txt y state/ch11-stabilizer.txt. Volver a revisar 11.9 y 11.10 si cambia la fase de lectura o la prueba. Sin cambios en emuladores.

Entrega ch10. Base sources/through-ch09.docx, generador scripts/build.py, render scripts/render.ps1, validación scripts/check_ch10.py. Integrar la versión publicada al continuar. Comprobadas 90 páginas, 116 entradas del índice y contrato parcial. Comparación a 96 ppp con la entrega anterior y revisión del capítulo nuevo. Aviso RPC de cierre tras exportación.
Evidencias en src/EMULATORS/Emulator.cpp, src/CORE/Computer.cpp 222–225, 405–587, CPU.cpp 220–358 y 792, OSIO.cpp, src/C64/C64.cpp, include/CORE/Chip.hpp, IO.hpp y cabeceras C64 y COMMODORE. Recorrido C64 por lectura, sin inyección de fallos. Prueba tests/TestZXSpectrumMemoryAccess/TestZXSpectrumMemoryAccess.cpp, binario existente exe/x86/TestZXSpectrumMemoryAccessD.exe en Debug Win32 x86 con SDL3 dummy y 48Standard-ENG.rom. Fetch shifts data access PAL 48K Full y PerCycle PASS. Ejecución limitada a los casos pertinentes, sin certificar la batería completa. Evidencia en state/ch10-spectrum.txt. Sin cambios en el código del emulador.

Entrega ch09. Base sources/through-ch08.docx, generador scripts/build.py, render scripts/render.ps1, validación scripts/check_ch09.py. Integrar la versión publicada al continuar. Comprobadas 80 páginas, 105 entradas del índice y contrato parcial. Comparación a 96 ppp con la entrega anterior y revisión del capítulo nuevo. Aviso RPC de cierre tras exportación.
Evidencias en include/CORE/Clock.hpp, src/CORE/Clock.cpp, include/CORE/Ticks.hpp, include/CORE/Computer.hpp, src/CORE/Computer.cpp, src/C264/C264.cpp, include/C64/C64.hpp, include/F6500/Instructions.hpp e include/FZ80/MCycle.hpp. Revisión de tests/TestCPU/TestCPU.cpp sin ejecutar la suite. Prueba sources/chapter-09-probe.cpp compilada con MSVC Debug Win32 (x86), /std:c++20 /MDd /D_DEBUG /Od /Zi /EHsc, include y lib/x86/CORED.lib. Ejecución correcta. 10 Hz, espera 130 ms y consultas cero, 1 1 0 1. Divisor 3 con 2,4,0,2 produce 0,2,2,2. Factor 2 y un ciclo dan 985248 y 3 ticks. Tras start y un ciclo 0 ticks. Sin cambios en CORE.

Entrega ch08. Base sources/through-ch07.docx, generador scripts/build.py, render scripts/render.ps1, validación scripts/check_ch08.py. Integrar la versión publicada al continuar. Comprobadas 71 páginas, 95 entradas del índice y contrato parcial. Comparación a 96 ppp con la entrega anterior y revisión del capítulo nuevo. Índice en tres páginas. La numeración interior desde la introducción se desplaza una página. Aviso RPC de cierre tras exportación.
Evidencias en include/EMULATORS/Emulator.hpp, src/EMULATORS/Emulator.cpp, emulators/C64Emulator/C64Emulator.cpp, include/C64/C64Emulator.hpp, src/C64/C64.cpp, include/ZXSpectrum/ZXSpectrumEmulator.hpp, include/CORE/Computer.hpp, src/CORE/Computer.cpp, ComputerHook.cpp, StdCommands.cpp (árbol local), Trap.cpp, src/C64/1530Datasette.cpp y src/COMMODORE/1530Datasette.cpp. Inspección de tests/TestZXSpectrumMemoryAccess. Nueve extractos cotejados con el código. Ejercicio y recorrido por análisis estático, sin ejecutar el emulador. Revisar 8.8 si cambia el nivel de reinicio en Emulator::run y 8.11 si cambia el retorno. Sin cambios en emuladores.

Entrega ch07. Base sources/through-ch06.docx, generador scripts/build.py, render scripts/render.ps1, validación scripts/check_ch07.py. Integrar la versión publicada al continuar. Comprobadas 61 páginas, 83 entradas del índice y contrato parcial. Comparación a 96 ppp con la entrega anterior y revisión del capítulo nuevo. Aviso RPC de cierre tras exportación.
Evidencias en include/CORE/NotifyObserver.hpp, Bus.hpp, Wire.hpp, Pulse.hpp, Latch.hpp, src/CORE/NotifyObserver.cpp, src/C64/C64.cpp, IOExpansionMemory.cpp, ExpansionPort.cpp e include/C64/IOExpansionMemory.hpp. Recorrido de cartucho por inspección. Prueba sources/chapter-07-probe.cpp compilada con MSVC Debug Win32 (x86), /std:c++20 /MDd /D_DEBUG /Od /Zi /EHsc, include y lib/x86/CORED.lib. Contadores 2 2 0 con nivel 1. Flancos A11 B10 A00 B00 B11 A10. Wire::peekTransition() consume el flanco (1 0 1), revisar 7.7 si se modifica. Bus 110 0 65 y 110 0 66. Latch 65 66. Sin cambios en CORE.

Entrega ch06. Se preservó el Word recibido en sources/through-ch05.docx, generador scripts/build.py, render scripts/render.ps1, validación scripts/check_ch06.py. Integrar la versión publicada al continuar. Comprobadas 53 páginas, 72 entradas del índice y contrato parcial. Comparación a 96 ppp con la entrega anterior y revisión del capítulo nuevo. Aviso RPC de cierre tras exportación.
Evidencias en include/CORE/MBElement.hpp, src/CORE/MBElement.cpp, Bus.cpp, Wire.cpp, Computer.cpp 158–204, 230–250, 317–401, InfoClass.cpp, Chip.cpp, src/C64/CIA1.cpp y src/COMMODORE/CIA/CIA.cpp. Prueba sources/chapter-06-probe.cpp compilada con MSVC Debug Win32 (x86), /std:c++20 /MDd /D_DEBUG /Od /Zi /EHsc, include y lib/x86/CORED.lib. Bus 7 y Wire 7, resultados (bus, cable, avisos) 0 0 0, 1 1 2, 0 1 2. disconnectFromWire borra en _buses. Sin cambios en CORE. Revisar 6.9 si se corrige.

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
SHA-256 BC9C97663F866346B40C39F9DC0C30239AFED2C3104196F5EA58352311527D84



















