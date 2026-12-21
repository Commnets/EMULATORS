# Project and ownership contract

Start at Emulators.sln, Directory.Build.props, Directory.Build.targets and two comparable .vcxproj files. Inspect solution mappings, references, property sheets, output names and working directories. Change shared build files only when required. Preserve filters, unrelated configurations and existing dependency direction.

| Location | Responsibility |
|---|---|
| include/<Machine>/ and src/<Machine>/ | Computer, Emulator, Memory, wiring and board-specific behavior |
| projects/<Machine>/ | Library, project metadata, command resources |
| emulators/<Machine>Commons/ and <Machine>Programs/ | Firmware and applicable examples |
| emulators/<Machine>Emulator/, <Machine>EmulatorC/, <Machine>EmulatorQt/ | Standalone, local and graphical entry points |
| monitors/R<Machine>Console/ | Remote client. Check actual naming exceptions. |
| tests/Test<Machine>.../ | Machine-specific executable checks or extend an appropriate existing suite |
| docs/<Machine>Data/ and setups/<Machine>/ | Canonical guide and distribution inputs |

Map responsibilities to existing classes before adding files. Identify Computer, Emulator, Memory, CommandBuilder and commands. Evaluate Screen, Sound, OSIO, IOPBuilder, PortManager, FileIO, Model and MainWindow according to actual hardware and profile. Document owner, borrowed pointers, construction, connections, reset, failed initialization and reverse destruction. Keep host UI and filesystem concerns out of devices.

Build the narrowest changed target first, then its consumers. Track Debug/Release and Win32/x64 mappings, including solution x86 aliases and selected SDL backend. Distinguish structural checks from actual build and execution. Keep Qt and console dependencies in their consumers.
