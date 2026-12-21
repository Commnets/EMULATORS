# Foreword

This guide is for a developer who has downloaded EMULATORS and wants to configure Windows, build the framework and start an emulator manually. It follows the repository projects and the dependency layout used by the maintained development environment. No AI agent or automated installation service is required.

The repository now selects SDL3 by default. Start with Debug x86 and prepare the SDL3 dependencies described below. The framework contains separate SDL2 and SDL3 implementations selected at compile time. SDL2 remains available by selecting version 2 and rebuilding the whole solution. Dependency validation, successful linking and functional emulator testing are separate checks; complete the first-run checks for your own build.

Commands assume PowerShell in the repository root unless a different directory is stated. Replace example installation roots with your own paths. Build dependencies must match the executable architecture. The 64-bit Visual Studio application can build the required 32-bit binaries.

# Quick start

1. Install Visual Studio 2022 with Desktop development with C++, the MSVC v143 x86/x64 tools and a Windows 10 or 11 SDK.
2. Extract the complete framework, including Directory.Build.props, Directory.Build.targets, build, include, src, projects, thirdparties and the machine resource folders.
3. Prepare the SDL3 dependencies listed in External dependencies. SDL3 Debug import libraries and DLLs retain their installed names without a trailing D.
4. Prepare RakNet and set RAKNET_HOME. Resolve the additional test-only JSON include path if you build the entire solution.
5. Define the five SDL3 environment variables. Restart Visual Studio and your developer shell after changing environment variables.
6. Keep EmulatorsSDLVersion set to 3. Open Emulators.sln and select Debug and x86 at solution level.
7. Run the validation target for C64EmulatorC. Resolve every reported missing dependency before building.
8. Clean and rebuild the entire solution, especially when replacing an SDL2 build. Prepare the C64 execution folder with the new executable, matching DLLs, bios directory and formatter resources.
9. Start C64EmulatorCD.exe from that execution folder. Enter RUN in its console and confirm that the machine reaches its BASIC startup screen.

The following chapters give the exact variables, filenames, commands and checks needed for these steps. A prebuilt executable included in a download is not a substitute for the executable produced by your own build.

# Tools and repository

## Install the Windows tools

Use Visual Studio Installer to install Visual Studio Community 2022 or another Visual Studio 2022 edition. Select Desktop development with C++. In Individual components, verify MSVC v143 C++ x64/x86 build tools and an installed Windows SDK. The projects select toolset v143 and SDK version 10.0, allowing Visual Studio to resolve an installed Windows 10 or 11 SDK. See source S1 in the appendices.

Open Developer PowerShell for VS 2022 for command-line builds. Run the following commands to check that the shell can find MSBuild and the compiler tools:

```powershell
Get-Command msbuild
Get-Command cl
Get-Command dumpbin
```

Visual Studio 2022 runs as a 64-bit program. Choose x86 in Emulators.sln for the initial build; this maps to Win32 in the individual C++ projects. Use Debug Win32 when building one vcxproj directly. Release and x64 configurations exist, but the local runtime verification baseline is Debug x86. Do not assume that an installed x64 DLL can be loaded by an x86 executable.

## Extract the complete repository

Use a writable directory, for example C:\Workspaces\EMULATORS. Keep the relative folder structure: project files use paths such as ../../include, ../../thirdparties and ../../lib. Do not copy a vcxproj out of its directory and expect these paths to remain valid.

| Directory or file | Purpose |
| --- | --- |
| Emulators.sln | Main Visual Studio solution. |
| include and src | Public headers and implementation sources. |
| projects | Framework projects and canonical formatter, help and definition resources. |
| emulators | Emulator projects, working folders and machine resources. |
| thirdparties | Bundled code including the reSID project. |
| exe, lib and obj | Build outputs, framework libraries and intermediate files. |
| tests, monitors and compilers | Diagnostics and framework tools. |
| setups and all.bat | Existing distribution assembly inputs and scripts. |

Some packages or resource folders may be absent in a source archive. Verify the required files instead of relying on the contents of an older installation. The first-run chapter identifies the files for a C64 example.

## Optional Qt Widgets applications

C64EmulatorQt is optional in Emulators.sln and declares Debug and Release for both x86 and x64. Install Qt VS Tools and register the Qt Widgets kit for the selected platform. The x86 configurations select 5.15.2_msvc2019, the Qt 5.15.2 MSVC 2019 32-bit kit. The x64 configurations select 6.2.4_msvc2019_64, the Qt 6.2.4 MSVC 2019 64-bit kit. Enable C64EmulatorQt for the chosen configuration in Configuration Manager to include it in a solution build. Building C64EmulatorQt also builds its QtConsole static library, even when QtConsole is unchecked in the solution configuration. QtConsole uses the same Qt kit and EmulatorsSDLVersion selection as the executable. Use the same architecture and build configuration for the selected SDL runtime and RakNet. The local verification baseline is Debug x86.

The x64 Qt configurations set `CONFIG += no_utf8_source` in qmake and exclude `-utf-8` from the Qt compiler options passed to MSVC. MSVC uses the Windows user code page for source files without an encoding marker.

The debugger uses emulators/C64EmulatorQt as the working directory for the BIOS, formatters and command reference files. It sets the matching Qt, selected SDL and RakNet runtime paths. The project copies C64Emulator_UserGuide.docx to the executable output directory so Help > User Guide can open it. When launching the executable directly from the build output, use the same working directory and make the matching Qt DLLs, the Windows platform plugin and the selected SDL and RakNet runtimes available through the usual runtime lookup. The Qt window hosts the C64 renderer and starts emulation automatically when it opens. For keyboard shortcuts, peripheral controls and debugging commands, open Help > User Guide and read Using the C64 Qt window.

The C64 section of all.bat copies C64EmulatorQt.exe from exe/x86 into emulators/C64EmulatorQt and stages another copy in setups/C64. Build C64EmulatorQt in Release x86 with the same EmulatorsSDLVersion before running all.bat. The application folder receives the BIOS, formatter, command reference, user guide and printer files, the selected SDL runtime, RakNet and Qt. Prepare Qt5Core.dll, Qt5Gui.dll, Qt5Widgets.dll and platforms/qwindows.dll in ../commonlibs/Qt5Win32 using the Release x86 Qt 5.15.2 kit. The script copies qt.conf from setups/C64 and makes vc_redist.x86.exe available in the application folder. Start the staged executable with emulators/C64EmulatorQt as its working directory.

The SDL2 and SDL3 C64 installers both install C64EmulatorQt.exe, qt.conf and the matching Qt 5 runtime. C64 Emulator Qt starts in the installation folder with /wSID /g for reSID sound and the CRT effect. Running C64EmulatorQt.exe without options selects ICF sound and leaves the CRT effect off.

ZXSpectrumEmulatorQt and ZX81EmulatorQt use the same Qt kits and SDL selector as C64EmulatorQt. In Configuration Manager, enable the project for the selected configuration to include it in a solution build. For local testing, build Debug x86 and start the project from Visual Studio. The debugger uses emulators/ZXSpectrumEmulatorC or emulators/ZX81EmulatorC for the existing runtime resources, with the selected Qt, SDL and RakNet paths. If command-line Qt/MSBuild cannot resolve the registered kit, pass QtInstallDir and QtToolsPath for the Qt 5.15.2 Win32 installation and its bin directory.

For distribution, prepare the matching Release Win32 executables and use the same Qt runtime supply as C64EmulatorQt. Run all.bat with the EmulatorsSDLVersion used to build the binaries. The individual Spectrum and ZX81 sections copy their executables, ROMs, system-variable tables, help, formatters, guides, printer templates and runtime files to emulators/ZXSpectrumEmulatorQt and emulators/ZX81EmulatorQt. Start each application with that folder as its working directory. The ZX81 executable defaults to ZX80. Select a ROM with /mZX80, /mZX811, /mZX812 or /mZX813.

The packaging phase copies the Qt executables to setups/ZXSpectrum and setups/ZX81 and invokes Inno Setup for the selected SDL backend. It writes one ZX80/ZX81 installer to setups/ZX81/output/ZX81Emulator.exe. SDL2 and SDL3 use that same path and filename. The installers place qt.conf next to the executable and qwindows.dll under platforms. ZX Spectrum Emulator Qt uses /w1 /g for 48 KiB. ZX80 Emulator Qt uses /mZX80 /g for 1 KiB. ZX81 Emulator Qt uses /mZX813 /w1 /g for ROM 3 and 16 KiB. Both Sinclair models in the combined package run ZX81EmulatorQt.exe.

# External dependencies

## Reference versions and downloads

The following versions identify the installations used during environment preparation. They are a compatibility reference, not a claim that arbitrary newer versions are interchangeable. The root folder names themselves can differ.

| Component | SDL2 reference | SDL3 reference |
| --- | --- | --- |
| Core | SDL 2.0.20 | SDL 3.4.0 |
| Images | SDL_image 2.0.5 | SDL_image 3.2.6 |
| Mixer | SDL_mixer 2.0.4 | SDL_mixer source snapshot named main |
| Primitives | SDL2_gfx 1.0.4 | SDL3_gfx 1.0.1 |
| Fonts | SDL_ttf 2.0.18 | SDL_ttf 3.1.0 |

Get SDL and the image, mixer and ttf extensions from their upstream projects and release archives, listed as S2 through S6. Get SDL2_gfx from the original author's project, S7. The SDL3_gfx installation is a separate SDL3-compatible port; use a source package that supplies the SDL3_gfxPrimitives.h header and the other files listed below. An identically named package should be checked against these requirements. Record its source revision locally. The installed SDL3_mixer main snapshot is not pinned to a release or commit, so its exact revision cannot be recovered from the folder name alone.

Header search paths are needed for all five components. Current project profiles link core and image where required. Mixer, gfx and ttf remain available as headers for future development; no current project enables mixer linking, and no gfx or ttf import libraries are added automatically. Framework audio uses SDL core directly.

## Prepare SDL2 binaries

Prebuilt release-only development archives may not supply the Debug binaries expected by this repository. Build the matching sources, or obtain an equivalent prepared dependency set. The installed legacy SDL2 Visual Studio projects were configured to produce Debug names ending in D. A fresh upstream package may require this setup explicitly.

1. Extract each dependency to its own directory. Build SDL core before image. Build mixer and ttf only if their functions will actually be linked or deployed.
2. Open the source solution in Visual Studio. Reference solutions are VisualC/SDL.sln, VisualC/SDL_image.sln, VisualC/SDL_mixer.sln and VisualC/SDL_ttf.sln. The gfx solution is SDL2_gfx.sln in its root.
3. If Visual Studio requests conversion, retain the source backup and retarget the library projects to your installed Windows SDK and v143 toolset. Select Debug Win32.
4. In each required DLL project's Debug properties, set Target Name to the expected D filename. For example, SDL2 becomes SDL2D and SDL2_image becomes SDL2_imageD. Let the import library follow the target name, or set its name explicitly under Linker, Advanced, Import Library.
5. For SDL core auxiliary projects, provide SDL2mainD.lib when Debug main support is needed. Release main support uses SDL2main.lib. Match the exact files in the library table in the SDL configuration chapter.
6. In extension projects, configure their include directories and link search paths to the selected core installation. Their Debug link input must use SDL2D.lib, so the generated DLL imports SDL2D.dll. Preserve inherited entries and the extension's codec dependencies.
7. Build the required projects and verify the output files. Configure output paths or copy the matching DLL and import library together to the directory layout below.

```text
<SDL root>\include\SDL.h
<SDL root>\VisualC\Win32\Debug\SDL2D.lib
<SDL root>\VisualC\Win32\Debug\SDL2D.dll
<image root>\SDL_image.h
<image root>\VisualC\Win32\Debug\SDL2_imageD.lib
<image root>\VisualC\Win32\Debug\SDL2_imageD.dll
<mixer root>\SDL_mixer.h
<mixer root>\VisualC\Win32\Debug\SDL2_mixerD.lib
<mixer root>\VisualC\Win32\Debug\SDL2_mixerD.dll
```

Renaming an existing import library alone does not change the DLL it references. Renaming an extension DLL alone does not change its imported SDL core name. Build or prepare the matching set, then inspect the result:

```powershell
dumpbin /dependents "$env:SDLIMAGE_HOME\VisualC\Win32\Debug\SDL2_imageD.dll"
```

Repeat for mixer only if enabling its link option in future development. The mixer binary paths above describe the optional binary layout; current projects need its header, not its import library or DLL. Keep the codec DLLs required by the image formats actually used. They may be loaded dynamically. Gfx needs its four public headers in its root, and legacy ttf needs SDL_ttf.h in its root. Building their DLLs is only necessary when their functions are actually linked or deployed.

## Prepare SDL3 dependencies

SDL3 uses include/SDL3/SDL.h. Image, mixer and ttf use include/SDL3_image, include/SDL3_mixer and include/SDL3_ttf. The gfx port has SDL3_gfxPrimitives.h, SDL3_framerate.h, SDL3_imageFilter.h and SDL3_rotozoom.h in its root.

The configured SDL3 import libraries are SDL3.lib, SDL3_image.lib and SDL3_mixer.lib in both Debug and Release. Keep the names produced by these installations. Place the binaries under VisualC/Win32/Debug or VisualC/Win32/Release as appropriate. If your build system emits another layout, stage the matching headers and binaries into the expected layout or deliberately update the shared properties. Do not alter the framework executable naming convention to match the dependency names.

Prepare SDL3 dependencies before the default framework build. SDL3 Debug and Release use the same DLL filenames; select binaries from the directory matching your configuration and architecture.

## RakNet and bundled third party code

The reference RakNet installation is 4.081. RAKNET_HOME points to its root, with Source containing headers and Lib containing the import libraries and runtime DLLs. The upstream archive is S8. An arbitrary current checkout is not guaranteed to produce the historical filenames expected by this framework.

For a source build, open RakNet_VS2008.sln, retarget the required DLL project to the installed toolset and build it in Win32. The samples are not required. Supply these outputs under RAKNET_HOME/Lib:

```text
RakNet_VS2008_DLL_Debug_Win32.lib
RakNet_VS2008_DLL_Debug_Win32.dll
RakNet_VS2008_DLL_Release_Win32.lib
RakNet_VS2008_DLL_Release_Win32.dll
```

Preserve the API expected by Source and keep the runtime DLL paired with its import library. Runtime architecture and ABI compatibility must be checked independently of filenames. The SDL validation target does not validate RakNet.

The repository includes thirdparties/resid and its RESID.vcxproj. Build it through Emulators.sln; do not download another SID implementation for the initial build. Its Debug output is RESIDD.lib. Other bundled machine-specific code remains under thirdparties and should be retained when extracting the framework.

## Additional requirements for a full solution build

TestInst6500 includes nlohmann/json.hpp. Its vcxproj currently contains the absolute include path C:\Workspaces\CPPTOOLS\json-develop\include. Obtain the nlohmann JSON headers from S9 and either provide that layout or change this include path in all affected configurations to your installation. The emulator itself does not require that test-specific absolute directory. Do not remove all tests from the solution merely to conceal a missing prerequisite.

CORE optionally imports packages/Microsoft.Windows.CppWinRT.2.0.220531.1/build/native/Microsoft.Windows.CppWinRT.props when it exists. Preserve existing packages; restore this NuGet package through Visual Studio only if your checkout requires it.

Inno Setup is needed only to build installers. The current distribution script invokes Inno Setup 6 from C:\Program Files (x86)\Inno Setup 6\iscc. Check or adapt that path to your installation before packaging. Source S10 provides the upstream installer and documentation.

# Windows environment

## Define the variables manually

Open Windows Settings and search for Edit the system environment variables. Open Environment Variables. Add the following names as user variables or system variables, consistently with how you launch Visual Studio. Enter the root directory as the value, without surrounding quotation marks. Save the dialogs and restart Visual Studio and the developer shell.

| Component | SDL2 variable | SDL3 variable |
| --- | --- | --- |
| Core | SDL_HOME | SDL3_HOME |
| Images | SDLIMAGE_HOME | SDL3IMAGE_HOME |
| Mixer | SDLMIXER_HOME | SDL3MIXER_HOME |
| Primitives | SDLGFX_HOME | SDL3GFX_HOME |
| Fonts | SDLTTF_HOME | SDL3TTF_HOME |

Also define RAKNET_HOME. Example roots can be C:\Workspaces\CPPLIBS\SDL2\SDL2-2.0.20-master and C:\Workspaces\CPPLIBS\RakNet-4.081. Each SDL extension has its own root. Your paths may differ, but their internal layout must match the shared properties.

The variable names are exact. SDLIMAGE_HOME is not SDL_IMAGEHOME, and SDL3_HOME includes an underscore. Confirm the values in the shell that will launch the build:

```powershell
Get-ChildItem Env:SDL*
Get-Item Env:RAKNET_HOME
Test-Path "$env:SDL3_HOME\include\SDL3\SDL.h"
Test-Path "$env:SDL3_HOME\VisualC\Win32\Debug\SDL3.lib"
Test-Path "$env:RAKNET_HOME\Source\RakPeerInterface.h"
Test-Path "$env:RAKNET_HOME\Lib\RakNet_VS2008_DLL_Debug_Win32.lib"
```

Each Test-Path should return True. Defining a variable does not install a library or create its required subdirectories. A shell opened before a system-variable change can still contain the old value.

## Keep runtime lookup explicit

Compiler include paths and linker library paths do not control Windows DLL lookup. For a reproducible manual launch, place the matching runtime DLLs beside the executable. An existing PATH entry can otherwise supply an unexpected DLL from an older installation.

Keep codec DLLs out of Windows system directories. Debug binaries require the Visual Studio Debug runtime; the standard redistributable targets Release.

# SDL configuration reference

## The selector and its propagation

Directory.Build.props defines EmulatorsSDLVersion as 3 unless a value was already supplied. Set it to 2 or 3, or pass /p:EmulatorsSDLVersion=2 to build the SDL2 backend explicitly. Use the same value for every project and every command involved in one build.

Each integrated vcxproj imports build/SDL.props. That sheet chooses dependency roots, fills EmulatorsSDLIncludeDirectories and resolves the import-library list. It also supplies MCHEMUL_SDL_VERSION through ClCompile PreprocessorDefinitions. The compiler therefore receives /DMCHEMUL_SDL_VERSION=2 or 3 for every source file inheriting that metadata.

The C++ selector headers CORE/SDL.hpp, CORE/SDLImage.hpp, CORE/SDLGfx.hpp and CORE/SDLTtf.hpp choose the external includes. CORE/incs.hpp includes all four. A project consuming that aggregate header needs gfx and ttf include paths even when it does not call their functions.

| File | Responsibility |
| --- | --- |
| Directory.Build.props | Repository default SDL selector. |
| build/SDL.props | Includes, version macro, dependency roots and link inputs. |
| Directory.Build.targets | Imports the shared validation target. |
| build/SDLValidation.targets | Validates required files before build preparation. |

## Project options and inherited settings

Declare project requirements before importing SDL.props. EmulatorsSDLLink enables core linking. EmulatorsSDLLinkImage and EmulatorsSDLLinkMixer add their components only when core linking is enabled. EmulatorsSDLLinkMain adds SDL2main only for SDL2. All four link options default to false. EmulatorsSDLLinkMixer is retained for future use but is not enabled by any current project.

EmulatorsSDLHeadersGfx and EmulatorsSDLHeadersTtf default to true. Keep them enabled for consumers of CORE/incs.hpp. They provide headers and validation, not linking. A header-only framework library can import the sheet without enabling SDL link options. Importing the sheet alone does not enable linking; VIC20CRTGenerator uses that profile.

Preserve %(AdditionalIncludeDirectories), %(PreprocessorDefinitions), %(AdditionalLibraryDirectories) and %(AdditionalDependencies) in project-local lists. These inherited entries bring in the shared configuration. Do not reintroduce direct SDL root paths and SDL import libraries into every vcxproj.

## Library and product names

| Component | SDL2 Debug | SDL3 Debug |
| --- | --- | --- |
| Core | SDL2D.lib | SDL3.lib |
| Images | SDL2_imageD.lib | SDL3_image.lib |
| Mixer if enabled | SDL2_mixerD.lib | SDL3_mixer.lib |
| Main if enabled | SDL2mainD.lib | No main import library |

SDL2 Release omits D. SDL3 Release keeps the same names as SDL3 Debug but selects the Release directory. The common search layout is VisualC/$(Platform)/$(Configuration) under each linked component root.

EMULATORS products follow their own convention independently: CORED.lib and C64EmulatorCD.exe are Debug products; CORE.lib and C64EmulatorC.exe are Release products. The SDL sheet does not rewrite TargetName or existing output directories.

# Build and validation

## Explicit library project dependencies

The main solution declares every internal library prerequisite explicitly, including transitive prerequisites. For example, a library depending on COMMODORE also declares CORE and F6500 rather than relying only on the COMMODORE edge. These entries establish build order; they are separate from an executable's linker input list.

The following table records the static library dependency graph. Solution build dependencies and executable linker inputs are separate settings; the table does not mean that every consumer links every object in each listed library.

| Library | Explicit internal prerequisites |
| --- | --- |
| CORE | None |
| RESID | None |
| ASSEMBLER | CORE |
| COMMS | CORE |
| F6500 | CORE |
| FZ80 | CORE |
| TEXASINSTRUMENTS | CORE |
| GENERALINSTRUMENTS | CORE |
| SINCLAIR | CORE |
| EMULS | CORE, ASSEMBLER, COMMS |
| CONSOLE | CORE, ASSEMBLER, COMMS, EMULS |
| COMMODORE | CORE, F6500, RESID, ASSEMBLER, COMMS, EMULS |
| C64 | CORE, F6500, RESID, ASSEMBLER, COMMS, EMULS, COMMODORE |
| VIC20 | CORE, F6500, RESID, ASSEMBLER, COMMS, EMULS, COMMODORE |
| C264 | CORE, F6500, RESID, ASSEMBLER, COMMS, EMULS, COMMODORE |
| ZX81 | CORE, FZ80, SINCLAIR, ASSEMBLER, COMMS, EMULS |
| ZXSpectrum | CORE, FZ80, SINCLAIR, ASSEMBLER, COMMS, EMULS |
| MSX | CORE, FZ80, TEXASINSTRUMENTS, GENERALINSTRUMENTS, ASSEMBLER, COMMS, EMULS |

SINCLAIR currently uses CORE only. Console implementation dependencies belong to consumers that actually use the CONSOLE library; the machine libraries in this table do not depend on it. VIC20 and C264 list RESID because their shared COMMODORE prerequisite contains the SID integration. These solution dependencies apply to all four solution configurations. Their structural consistency has been checked; a complete build remains the separate compilation check.

## Executable linker inputs

Current projects no longer enable SDL_mixer linking. The six emulator variants without the final C in their names omit CONSOLE; their local console counterparts retain it. ZX81Emulator, ZX81EmulatorC, RZX81Console, ZXSpectrumEmulator, ZXSpectrumEmulatorC and RZXSpectrumConsole omit RESID. Each rule applies to Debug and Release on Win32 and x64, preserving the framework's Debug D suffix.

VIC20CRTGenerator links CORE as its only internal library and does not enable SDL linking. Its VIC20 namespace belongs to local generator classes. It imports the SDL property sheet for header validation.

RMSXConsole is the remote client for MSXEmulator. Build both projects with the same SDL backend, platform and configuration. RMSXConsole enables SDL and SDL_image linking through the property sheet. Its Win32 build also links MSX, TEXASINSTRUMENTS, GENERALINSTRUMENTS, FZ80, ASSEMBLER, COMMS, EMULS, CORE, CONSOLE and RakNet. Use the matching Debug or Release libraries.

Build each standalone emulator and its remote client in Release Win32 with the same SDL version before running all.bat. For MSX, the script copies RMSXConsole.exe from exe/x86 to monitors/RMSXConsole and setups/MSX. See “Remote console executables and resource files” for all six pairs and a connection test.

Other existing SDL core, image, SDL2main and RakNet link choices are preserved pending a separate review of the object files brought into each executable. An unused-looking API at the entry point is insufficient evidence to remove a library: shared framework code can introduce references. The static library build-order table above is maintained separately from these linker inputs.

## Validate before compiling

From Developer PowerShell at the repository root, run:

```powershell
msbuild emulators\C64EmulatorC\C64EmulatorC.vcxproj `
  /t:ValidateEmulatorsSDL /p:Configuration=Debug /p:Platform=Win32
```

The target checks the selector, dependency roots and concrete header files. It checks import libraries only when enabled by the project profile. Gfx and ttf are checked as headers, without requiring their DLLs or import libraries. Add /p:EmulatorsSDLVersion=3 to inspect SDL3 dependencies without compiling the emulator.

Directory.Build.targets imports this target automatically. It runs before PrepareForBuild and is skipped for Visual Studio design-time builds and projects not importing SDL.props. Success proves file presence, not binary architecture, ABI compatibility, complete source compilation or runtime resolution. It does not validate RakNet, ROMs or DLLs.

## Compile the selected SDL backend

Open Emulators.sln. In Configuration Manager select Debug and x86. Ensure the required library projects, RESID and the emulator are enabled for build. Use Build Solution. For a clean command-line build:

```powershell
msbuild Emulators.sln /t:Rebuild `
  /p:Configuration=Debug /p:Platform=x86 /p:EmulatorsSDLVersion=3
```

Use the solution to build dependencies in their declared order. An individual executable vcxproj may also depend on libraries supplied through solution dependencies; building it alone from a clean checkout is not a substitute for the complete solution build.

Expected Debug outputs include lib/x86/CORED.lib, lib/x86/RESIDD.lib and exe/x86/C64EmulatorCD.exe. Framework objects are under obj/<project>/x86/Debug. Check the actual build output and timestamp; do not launch an older executable left in a project directory.

## Switching SDL versions

Output directories remain shared between SDL2 and SDL3 by design. When changing the selector, clean and rebuild the whole solution. Do not mix object files or framework libraries from different SDL versions.

1. Change the selector or provide the same /p:EmulatorsSDLVersion value to every command.
2. Validate dependencies and clean the complete solution for the chosen configuration.
3. Rebuild all required projects for that version.
4. Prepare matching runtime DLLs manually in every execution folder.

```powershell
msbuild Emulators.sln /t:Clean `
  /p:Configuration=Debug /p:Platform=x86 /p:EmulatorsSDLVersion=3
msbuild Emulators.sln /t:Rebuild `
  /p:Configuration=Debug /p:Platform=x86 /p:EmulatorsSDLVersion=3
```

The examples above select SDL3. To return to SDL2, use version 2 for both commands and replace the runtime DLL set manually. Rebuild the whole framework; an existing executable or import library may belong to the previous backend. The six emulator entry-point files include SDL3/SDL_main.h only for their Windows-subsystem branch; console entry points remain native. SDL3 does not use an SDLmain import library. Debug console startup does not validate the Windows-subsystem startup used by Release.

SDL3 sizes the initial window using the emulator's visibility factors and SDL_GetWindowDisplayScale for the monitor where the window is created. It creates the window hidden, requests the scaled size, centers it on that same monitor and shows it after renderer setup. On Windows at 250 percent, a 384 by 274 framebuffer with a twofold visibility factor requests a 1920 by 1370 client area. Logical rendering resolution stays unchanged. Manual resizing remains available; moving between monitors does not automatically resize the window. SDL2 retains its previous behavior.

Functional verification remains necessary after switching: check video, resizing, audio, keyboard, joystick assignments, captures, injected keystrokes and shutdown. ZX81 and ZX Spectrum regression tests have known SDL2 execution failures; a passing build does not mean those regression suites pass. Keep their results separate from new SDL3 runtime checks.

# First run with C64

## Prepare one self contained execution folder

The executable directory and the working directory are distinct concepts. C64EmulatorC opens ./C64.fmt, and C64 memory loads ROMs from ./bios. Relative paths are resolved from the process working directory. Prepare one folder and start the program from that folder.

The example below creates run/C64 inside your checkout and copies the freshly built Debug executable. It copies the canonical formatter and help resources used by the C64, Commodore, console, CORE and assembler layers. These commands are manual instructions; the build does not execute them automatically.

```powershell
$repo = (Get-Location).Path
$run = Join-Path $repo 'run\C64'
New-Item -ItemType Directory -Path $run -Force | Out-Null
Copy-Item "$repo\exe\x86\C64EmulatorCD.exe" $run -Force
foreach ($module in 'C64','COMMODORE','CONSOLE','CORE','ASSEMBLER') {
  foreach ($extension in '*.fmt','*.hlp','*.ps') {
    Get-ChildItem "$repo\projects\$module" -Filter $extension -File |
      Copy-Item -Destination $run -Force
  }
}
Copy-Item "$repo\emulators\C64Commons\bios" $run -Recurse -Force
```

C64.fmt includes Commodore.fmt and LocalConsole.fmt; Commodore.fmt includes Standard.fmt. Keeping the dependency chain together avoids missing formatter definitions after startup. The default English ROM files are:

```text
bios/basic.901226-01.bin
bios/characters.901225-01-ENG.bin
bios/kernal.901227-03-ENG.bin
```

If the downloaded archive does not contain those images, supply the exact matching ROM resources before launching. Other languages and machine models require different images. Do not rename an unrelated ROM to satisfy a filename check.

## Place the Debug runtime DLLs

For SDL3 Debug Win32, copy SDL3.dll and SDL3_image.dll from their corresponding VisualC/Win32/Debug directories. Copy the auxiliary codec DLLs required by image as well. Copy RakNet_VS2008_DLL_Debug_Win32.dll from RAKNET_HOME/Lib. Current projects do not link SDL_mixer and do not require its DLL for framework audio. For an SDL2 build, instead use SDL2D.dll and SDL2_imageD.dll from the SDL2 roots.

```powershell
foreach ($root in $env:SDL3_HOME,$env:SDL3IMAGE_HOME) {
  Get-ChildItem "$root\VisualC\Win32\Debug" -Filter '*.dll' -File |
    Copy-Item -Destination $run -Force
}
Copy-Item "$env:RAKNET_HOME\Lib\RakNet_VS2008_DLL_Debug_Win32.dll" `
  $run -Force
```

Inspect duplicate filenames if your dependency packages contain multiple copies of SDL core. Use the core DLL from SDL3_HOME as the authority for SDL3 builds and restore it after extension copies if necessary. For SDL2 use SDL_HOME. The gfx and ttf functions are not currently linked, so including their headers alone does not require their DLLs.

## Launch and verify

```powershell
Push-Location $run
.\C64EmulatorCD.exe
Pop-Location
```

In the local console, HELP lists available operations, RUN starts or resumes CPU execution, and QUIT exits the console. Confirm the expected C64 BASIC startup screen, keyboard input and normal shutdown. Sound can be checked with a known program that produces audio; an idle BASIC screen is not an audio test.

For Visual Studio debugging, set C64EmulatorC as the startup project. Under Debugging, set Working Directory to the folder you prepared. The debugger normally launches the executable from its configured build output directory; its DLLs must also be reachable there. Alternatively set Command to the prepared executable when intentionally debugging that copy and refresh it after rebuilding.

## Other machines

Apply the same distinction between executable, DLL location and working directory to other machines. Use their own canonical formatter files and machine resources, rather than copying C64 files into every folder.

| Family | Resource root in emulators | Maintained user guide |
| --- | --- | --- |
| C64 | C64Commons/bios | docs/C64Data/C64Emulator_UserGuide.docx |
| VIC20 | VIC20Commons | docs/VIC20Data/VIC20Emulator_UserGuide.docx |
| C264 | C264Commons | docs/C264Data/C264Emulator_UserGuide.docx |
| ZX80 and ZX81 | ZX81Commons | docs/ZX81Data/ZX81Emulator_UserGuide.docx |
| Spectrum | ZXSpectrumCommons | docs/ZXSpectrumData/ZXSpectrumEmulator_UserGuide.docx |
| MSX | MSXCommons | docs/MSXData/MSXEmulator_UserGuide.docx |

Consult the selected machine guide for exact model, language and ROM requirements. The console executable variants end in C before the Debug suffix D; the standalone MSXEmulator.exe supports remote communication with /o. The Qt window uses local commands. Start with a local console variant to minimize first-run configuration.

## MSX Qt distribution

Build MSXEmulatorQt separately in Release x86 before running all.bat. The project is optional in Emulators.sln. It uses QtConsole, Qt 5.15.2 for Win32 and the same SDL selection as the other MSX applications. For local Debug x86 work, Visual Studio starts MSXEmulatorQtD.exe in emulators/MSXEmulatorC so it can find the BIOS and command files.

Keep the nine ROM files in emulators/MSXCommons/bios. The MSX section of all.bat copies them into the bios subdirectory of MSXEmulator, MSXEmulatorC, MSXEmulatorQt and setups/MSX. Keep the English SVI728 ROM even when using another model. The display uses its character patterns.

Prepare the Win32 Release runtime in ../commonlibs, including Qt5Core.dll, Qt5Gui.dll, Qt5Widgets.dll and platforms/qwindows.dll under Qt5Win32. The script copies these files and setups/MSX/qt.conf into the Qt distribution. Run MSXEmulatorQt.exe /mCANONV20 from emulators/MSXEmulatorQt to check that the model title and BASIC appear without a Qt SDK on PATH.

The selected MSX installer in setups/MSX/output includes all three applications. MSX Emulator Qt starts MSXEmulatorQt.exe with /mSVI728 /w0 /g for a Spectravideo SVI-728 with 64 KiB of internal RAM. Running the executable without arguments starts the Standard model with 16 KiB.

# Distribution and setup

Runtime deployment remains manual. Directory.Build.props sets VcpkgApplocalDeps to false, disabling vcpkg automatic DLL copying after linking and its applocal.ps1 invocation. Build does not deploy SDL DLLs, assemble resources or update installer inputs. Keep version, architecture and configuration consistent in each destination folder.

The existing all.bat script is an assembly and packaging script, not a prerequisite installer or an MSBuild entry point. It copies executables from exe/x86, refreshes resource files in project execution directories and setup staging areas, and calls Inno Setup. It also deletes and replaces resource files and references multiple machine tools. Review the whole script and its expected outputs before using it on a fresh checkout. Do not use it as the quick-start command.

all.bat reads EmulatorsSDLVersion directly from Directory.Build.props through MSBuild and assigns the evaluated value to its local SDLVERSION variable. Do not maintain a second manual selection in the script. It locates MSBuild 17.8 or later with vswhere.exe from the Visual Studio Installer and evaluates the property without compiling. A missing tool, failed query, or value other than exactly 2 or 3 stops the script with exit code 1 before deployment. An invalid value displays "ERROR: SDLVERSION must be 2 or 3." Temporary query files are removed after evaluation.

Change the central selector, then clean and rebuild the whole solution before packaging. Reading the current configuration does not identify how existing executables were compiled. A previous build with a command-line /p:EmulatorsSDLVersion override does not change the persistent selector; ensure that the packaging query resolves the version used for the binaries being distributed.

### Preparing the examples

Phase 3 of all.bat prepares each machine immediately before invoking Inno Setup. To rebuild just one example folder, open a command prompt in the repository root and run the following command. It uses Windows PowerShell and leaves the installer executable unchanged.

```
setups\Commons\CopyExamples.bat C64
```

Replace C64 with VIC20, C264, ZX81, ZXSpectrum or MSX as needed. Each line in `setups/<machine>/Examples.lst` pairs a source path relative to `emulators/<machine>Programs` with its destination folder. For example, `KEY\HW.key|KEY` places HW.key in the KEY folder. Preserve the separate ZX80 and ZX81 paths because both contain HW.key.

Edit the list or the machine’s `ExamplesREADME.txt` in setups. The preparation script copies the latter to `Examples\README.txt` and removes stale files from the generated tree. Keep personal work elsewhere. If a source is missing or two entries have the same destination, correct the list and rerun the command before compiling the installer.

Check the staged files against the list. The six packages contain 106 examples in total, plus one README per package. C64 has 33, VIC20 and C264 have 21 each, ZX81 has 12 across both models, ZX Spectrum has 11 and MSX has 8. Both common Inno Setup scripts include the tree recursively under the application’s Examples folder. After installation, open its README and try the first exercise from the application directory.

### Checking the installer inputs

For a release installer, first prepare a complete Release binary and runtime set for the intended architecture. Inspect setups/<machine>/<machine>SDL2.iss or <machine>SDL3.iss and its matching setups/Commons/CommonsSDL2.iss or CommonsSDL3.iss. The common scripts select the corresponding SDL core, image, mixer, gfx and ttf DLLs and include a Win32 RakNet Release DLL and the x86 Visual C++ redistributable. Those inputs must exist and match the packaged executable.

Changing EmulatorsSDLVersion does not rewrite the Inno Setup scripts or replace files in setups/Commons. Preparing the SDL3 installer inputs does not establish that the framework migration is complete or that SDL3 executables run correctly. Debug executables are development artifacts; do not assume that the release redistributable supplies their Debug C++ runtime.

Where SDL3 Debug and Release share an execution folder, replace the runtime set when changing configuration: both use filenames such as SDL3.dll. The latest copied DLLs determine what is available, independently of the D suffix on an EMULATORS executable.

**Shortcut definitions.** Check the machine’s SDL2 and SDL3 scripts before the common include. MyAppParameters sets the standalone arguments. MyAppConsoleParameters adds /p10,101. MyAppQtParameters reuses the standalone settings when Qt is available.

**Two Sinclair models.** MyAlternativeShortcutName adds the ZX80 entries. MyAlternativeAppParameters, MyAlternativeAppConsoleParameters and MyAlternativeAppQtParameters select the ZX80 settings for the same three executables. The primary entries select the ZX81.

**Common scripts.** In both Commons scripts, check the desktop tasks and the Parameters and WorkingDir fields in the Start menu and desktop entries. Quick Launch and the optional launch at the end of setup use MyAppParameters. For the combined installer this starts the ZX81.

### Installed applications and shortcuts

The six installers offer 19 launch shortcuts for seven machines. Open the Commnets Games group in the Start menu or select individual desktop shortcuts during setup. The ZX80/ZX81 installer offers six independent choices.

| Shortcut | Executable | Arguments |
| --- | --- | --- |
| C64 Emulator | C64Emulator.exe | /wSID /g |
| C64 Emulator Console | C64EmulatorC.exe | /wSID /g /p10,101 |
| C64 Emulator Qt | C64EmulatorQt.exe | /wSID /g |
| C264 Emulator | C264Emulator.exe | /mCP4 /g |
| C264 Emulator Console | C264EmulatorC.exe | /mCP4 /g /p10,101 |
| VIC20 Emulator | VIC20Emulator.exe | /w0 /g |
| VIC20 Emulator Console | VIC20EmulatorC.exe | /w0 /g /p10,101 |
| ZX80 Emulator | ZX81Emulator.exe | /mZX80 /g |
| ZX80 Emulator Console | ZX81EmulatorC.exe | /mZX80 /g /p10,101 |
| ZX80 Emulator Qt | ZX81EmulatorQt.exe | /mZX80 /g |
| ZX81 Emulator | ZX81Emulator.exe | /mZX813 /w1 /g |
| ZX81 Emulator Console | ZX81EmulatorC.exe | /mZX813 /w1 /g /p10,101 |
| ZX81 Emulator Qt | ZX81EmulatorQt.exe | /mZX813 /w1 /g |
| ZX Spectrum Emulator | ZXSpectrumEmulator.exe | /w1 /g |
| ZX Spectrum Emulator Console | ZXSpectrumEmulatorC.exe | /w1 /g /p10,101 |
| ZX Spectrum Emulator Qt | ZXSpectrumEmulatorQt.exe | /w1 /g |
| MSX Emulator | MSXEmulator.exe | /mSVI728 /w0 /g |
| MSX Emulator Console | MSXEmulatorC.exe | /mSVI728 /w0 /g /p10,101 |
| MSX Emulator Qt | MSXEmulatorQt.exe | /mSVI728 /w0 /g |

**Display and sound.** All shortcuts enable the CRT effect with /g. On C64, /wSID also selects reSID. Omit the options for the executable defaults.

**Machine and memory.** /mCP4 selects the Plus/4 with 64 KiB. /w0 keeps the VIC20 unexpanded at 5 KiB. On ZX81, /w1 selects 16 KiB. On Spectrum it selects 48 KiB. The MSX shortcuts select the SVI-728 with 64 KiB.

**Local console.** Console shortcuts connect the Typewriter (10) and the program injection device (101). Open Examples\README.txt for the first exercise. Qt shortcuts leave peripheral selection to the user.

**Customize a shortcut.** Right-click it and open Properties. Edit the arguments after the path in Target. Keep Start in set to the installation folder.

### Remote console executables and resource files

The standalone emulator accepts remote commands when started with /o. Its client reads the files below relative to the client’s working directory.

| Machine | Remote client | Reply format | Command help |
| --- | --- | --- | --- |
| C64 | R64Console.exe | C64RConsole.fmt | C64RConsole.hlp |
| C264 | R264Console.exe | C264RConsole.fmt | C264RConsole.hlp |
| VIC20 | RVIC20Console.exe | VIC20RConsole.fmt | VIC20RConsole.hlp |
| ZX81 | RZX81Console.exe | ZX81RConsole.fmt | ZX81RConsole.hlp |
| ZXSpectrum | RZXSpectrumConsole.exe | ZXSpectrumRConsole.fmt | ZXSpectrumRConsole.hlp |
| MSX | RMSXConsole.exe | MSXRConsole.fmt | MSXRConsole.hlp |

**Development folders.** Phase 1 of all.bat copies the executables from exe/x86 and refreshes the resources in each working folder. For C64, use emulators/C64Emulator, emulators/C64EmulatorC and monitors/R64Console. Each folder takes its name from the executable without .exe.

**Installer inputs.** Phase 3 stages the client and both sets of resources in setups/<machine> for Inno Setup. Check the .iss file for both pairs, such as C64.fmt and C64.hlp for local use and C64RConsole.fmt and C64RConsole.hlp for remote use.

**Shared files.** Keep the files referenced by the ?./ lines with the client. These include Standard.hlp, Standard.fmt and Default.fmt, plus Commodore or SINCLAIR files as appropriate. MSX also uses TexasInstruments.hlp, TexasInstruments.fmt and GeneralInstruments.fmt.

**System variables.** Check the emulator folder for ZX80SysVars.txt and ZX81SysVars.txt in the combined ZX80/ZX81 package, ZXSpectrumSysVars.txt for Spectrum and MSXSysVars.txt for MSX. Keep the files with their emulator when copying a runtime folder.

**Test an installation.** The installed shortcuts omit /o. Open two command prompts in the installation folder. In the first, run one of these commands to enable remote access with the corresponding shortcut settings.

```text
C64Emulator.exe /wSID /g /o
C264Emulator.exe /mCP4 /g /o
VIC20Emulator.exe /w0 /g /o
ZX81Emulator.exe /mZX80 /g /o
ZX81Emulator.exe /mZX813 /w1 /g /o
ZXSpectrumEmulator.exe /w1 /g /o
MSXEmulator.exe /mSVI728 /w0 /g /o
```

In the second window, run the matching client from the table. Both ZX80 and ZX81 use RZX81Console.exe. For C64, run R64Console.exe and enter HELP VICII for a local description, then REGISTERS for a reply from the emulator. The client sends commands to 127.0.0.1 on port 60000 and listens on 60001.

# Troubleshooting

## Dependency validation errors

| Error | Meaning and action |
| --- | --- |
| SDL001 | The selector is not 2 or 3. Correct Directory.Build.props or the command-line property. |
| SDL002 | A required root is empty. Define the named environment variable and restart the build process. |
| SDL003 | A selected root does not exist. Correct the path or restore the installation. |
| SDL004 | A required header or import library is missing. Check the filename, root layout, platform and configuration printed in the error. |

CORE and other headers-only profiles do not require SDL import libraries. Executables validate only their enabled link components. If a custom project does not receive validation, confirm its explicit import of build/SDL.props and the inherited root Directory.Build.targets.

## Compiler and linker errors

For missing MCHEMUL_SDL_VERSION, check the SDL.props import and %(PreprocessorDefinitions) inheritance. For missing SDL3 or extension headers, check the dependency root, package layout and inherited include directories.

For LNK1104 on SDL2D.lib, check its filename and selected directory. For CORED.lib or another framework library, ensure its prerequisite project was built through the solution. For LNK1112 or similar conflicts, check x86 versus x64 across all objects and libraries.

For missing nlohmann/json.hpp in TestInst6500, configure the test-only include path described earlier. Install missing Windows SDK or v143 tools, or deliberately retarget the affected projects. SDL validation does not check these prerequisites.

## Startup and resource errors

A missing DLL message is a runtime deployment issue. Check both direct imports and extension codec dependencies. Use dumpbin /dependents on the executable and dependency DLLs, and dumpbin /headers to inspect architecture. Windows status 0xC000007B commonly indicates an incompatible binary format such as an x86/x64 mismatch; investigate the loaded files rather than emulator timing.

For missing C64.fmt or BIOS files, check the working directory, formatter include chain and relative resource layout. Review C64E.log there. Confirm that you launched the freshly built executable rather than an older copy.

## Remote console and system variables

**Unexpected startup settings.** Compare Target and Start in with the shortcut table and the installation folder. For example, ZX81Emulator.exe alone starts a ZX80. The ZX81 shortcut supplies /mZX813 /w1 /g. If you launch a program directly, pass the same arguments to reproduce the shortcut settings.

**No reply.** Check /o and the ports. For a different port pair, start C64Emulator.exe /wSID /g /o /u61000 and R64Console.exe /i127.0.0.1:61000 /p61001. HELP runs in the client, so use REGISTERS to test the connection.

**Missing help or incorrect formatting.** Check the client’s working directory and restore the matching .hlp or .fmt files and their includes. Restart the client. For an oversized memory reply, request a smaller range.

**Missing system variables.** Run SYSVAR D_FILE on a Sinclair ZX80 or ZX81. If the definition is missing, restore the original system variable files in the emulator’s working directory and restart it. The remote client does not load these files.

**Empty display file.** Wait for BASIC to initialize. On ZX80, DFDUMP uses D_FILE and DF_END. On ZX81 it uses D_FILE and VARS. Use SYSVAR to inspect each pointer. An end address at or below D_FILE produces an empty dump.

# Appendices

## Reference checklist

- Visual Studio 2022 v143 and a Windows SDK are installed.
- The selected SDL roots and RAKNET_HOME are visible in the build shell.
- Debug SDL2 libraries and DLLs carry the expected D suffix.
- Gfx and ttf headers are available to CORE/incs.hpp consumers.
- Test-only JSON headers are configured when building the full solution.
- ValidateEmulatorsSDL succeeds for the selected executable profile.
- The whole solution has been rebuilt after an SDL version change.
- The executable, DLLs, working directory, BIOS and formatter chain match.
- Each shortcut has the expected executable, arguments and working folder. Confirm the model, RAM and CRT effect. Check both sets of Sinclair shortcuts.
- In the local console, confirm that devices 10 and 101 are connected. With /o on the standalone emulator, verify HELP and a remote reply to REGISTERS.

## Sources and verification scope

The guide was checked against Directory.Build.props, Directory.Build.targets, build/SDL.props, build/SDLValidation.targets, Emulators.sln, the C64EmulatorC entry point, C64 memory ROM paths, canonical formatter includes, all.bat and the Inno Setup scripts. During initial SDL preparation, environment validation succeeded for 51 integrated project files with both SDL versions in Debug Win32. The unused legacy IO project has since been removed, leaving 50 SDL-integrated projects. Those validation runs did not compile or run SDL3 and did not establish a fresh-machine installation result. The static library dependency graph was subsequently checked for explicit transitive closure, valid project identifiers and absence of cycles. The five linker cleanup groups described above were checked structurally across all four project configurations, without compilation or execution. Further executable and test dependency normalization remains pending.

S1 Microsoft C++ installation instructions
https://learn.microsoft.com/en-us/cpp/build/vscpp-step-0-installation

S2 SDL core source and release archives
https://github.com/libsdl-org/SDL/releases
https://github.com/libsdl-org/SDL/releases/tag/release-2.0.20

S3 SDL_image sources and release archives
https://github.com/libsdl-org/SDL_image/releases

S4 SDL_mixer sources and release archives
https://github.com/libsdl-org/SDL_mixer/releases

S5 SDL_ttf sources and release archives
https://github.com/libsdl-org/SDL_ttf/releases

S6 SDL3 migration reference
https://wiki.libsdl.org/SDL3/README-migration

S7 SDL2_gfx original project
https://www.ferzkopp.net/Software/SDL2_gfx/Docs/html/index.html

S8 RakNet upstream archive
https://github.com/facebookarchive/RakNet

S9 nlohmann JSON source and releases
https://github.com/nlohmann/json

S10 Inno Setup project and documentation
https://jrsoftware.org/inno-setup

The source and binary preparation steps describe the observed repository contract. Converting older dependency projects or substituting releases may require source-level compatibility work. Record any such changes rather than assuming that the folder name alone identifies a reproducible dependency build.
