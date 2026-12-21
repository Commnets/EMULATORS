# Selecting repository examples

Paths are relative to the repository root. Inspect the current implementation and its consumers before using a pattern. Compare at least two nearby machines for core work. Choose per responsibility and record why the other candidate fits less well.

| Family | Start here | Decision to examine |
|---|---|---|
| C64 | src/C64/C64.cpp, emulators/C64EmulatorQt/C64MainWindow.cpp, tests/TestVICIIStop | PLA and chip wiring, disk and printer integration, controller actions and VIC-II events. Check C64Commons/bios for nested resources. |
| C264 | src/C264/C264Emulator.cpp, Memory.cpp and ROMRAMSwitch.cpp in that directory | C16, C116 and Plus/4 selection, model-specific RAM options, ROM overlays and TED. |
| VIC20 | src/VIC20/VIC20Emulator.cpp, tests/TestVIATimer and tests/TestVICIGraphics | Expansion and region restrictions, CPU versus video visibility, guarded pixel buffers, timed writes and interrupt isolation. |
| MSX | src/MSX/Model.cpp, MSX.cpp, PortManager.cpp, emulators/MSXEmulatorQt/MSXMainWindow.cpp | Model ownership, port selection, vendor VDP and sound libraries, VDP memory operations. Use the MSX user guide for Qt organization. |
| ZX81 | src/ZX81/ZX81Emulator.cpp, include/ZX81/CZ80.hpp, tests/TestZX81Video | ZX80 default, ZX81 ROM revisions, CPU and video interaction, model-aware loading and naming. |
| ZXSpectrum | include/ZXSpectrum/CZ80.hpp, src/ZXSpectrum/ContendedMemory.cpp, tests/TestZXSpectrumMemoryAccess | Bus timing, ULA interaction and contention. Compare the direct FZ80 CPU in MSX. |

All six have standalone, local and remote examples. For Qt start with C64, MSX, ZX81 or ZXSpectrum. Confirm current projects in Emulators.sln and compare corresponding setups and all.bat. A project entry or a historical test log alone establishes no runtime result.
