# Installer preparation and verification

Use this independent procedure for Windows distribution with $emulators-windows-build-runtime. Work from the resource manifest and delivery matrix.

1. Inspect all.bat, setups/Commons/CommonsSDL2.iss and CommonsSDL3.iss, and a comparable family's scripts. Identify shared definitions, source paths, shortcuts, working directories and output names. Check both <Machine>SDL2.iss and <Machine>SDL3.iss when supported.
2. Separate solution build coverage from the selected release. Confirm the current release profile (historically Release Win32), EmulatorsSDLVersion, matching binaries, remote pair, runtime libraries and Qt kit. Avoid mixing builds. Check for shared installer output names before switching SDL versions.
3. Trace each required copy into emulators/, monitors/ and setups/ as applicable. Propagate failures for mandatory inputs. Check guide identity, firmware policy, examples, icons, tables, help and formatters. For Qt verify qt.conf beside the executable and the platform plugin where it resolves. Check declared shortcuts and their working directories.
4. Test three locations separately. Run the development build, then the prepared distribution without developer dependencies, then the installed product in an authorized test environment. Build the installer for the selected backend. Record exact commands, artifact identity, architecture and runtime versions.
5. Verify first launch, firmware provisioning, each shipped entry point, remote connection, guide and command help, a representative media operation and clean exit. Record missing or stale resources. If installation is unavailable, report the blocked check and leave M6 unclaimed. Never infer both backends passed from one installation.
