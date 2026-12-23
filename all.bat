REM BAT file to build up the solution
REM Ignacio Cea Forniés.
REM EMULATORS frameowrk
REM 1.1.2024

setlocal DisableDelayedExpansion

REM Read the same SDL selection used by the Visual Studio projects.
set "SDLVERSION="
set "SDLMSBUILD="
set "SDLVSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%SDLVSWHERE%" (
	echo ERROR: Cannot locate vswhere.exe. Install the Visual Studio Installer.
	exit /b 1
)
if not defined TEMP (
	echo ERROR: TEMP is not defined. Cannot query the SDL version.
	exit /b 1
)

set "SDLQUERYDIR=%TEMP%\EMULATORS-SDL-%RANDOM%-%RANDOM%"
mkdir "%SDLQUERYDIR%" >nul 2>&1
if errorlevel 1 (
	echo ERROR: Cannot create the temporary directory for the SDL version query.
	exit /b 1
)

"%SDLVSWHERE%" -latest -products * -requires Microsoft.Component.MSBuild -version "[17.8,)" -find MSBuild\Current\Bin\MSBuild.exe >"%SDLQUERYDIR%\msbuild.txt"
if errorlevel 1 (
	del /q "%SDLQUERYDIR%\msbuild.txt" >nul 2>&1
	rd "%SDLQUERYDIR%" >nul 2>&1
	echo ERROR: Visual Studio discovery failed.
	exit /b 1
)
for /f "usebackq delims=" %%M in ("%SDLQUERYDIR%\msbuild.txt") do set "SDLMSBUILD=%%M"
del /q "%SDLQUERYDIR%\msbuild.txt" >nul 2>&1
if not defined SDLMSBUILD (
	rd "%SDLQUERYDIR%" >nul 2>&1
	echo ERROR: MSBuild 17.8 or later was not found.
	exit /b 1
)

"%SDLMSBUILD%" "%~dp0Directory.Build.props" /nologo -getProperty:EmulatorsSDLVersion >"%SDLQUERYDIR%\version.txt"
if errorlevel 1 (
	type "%SDLQUERYDIR%\version.txt"
	del /q "%SDLQUERYDIR%\version.txt" >nul 2>&1
	rd "%SDLQUERYDIR%" >nul 2>&1
	echo ERROR: Cannot read EmulatorsSDLVersion from Directory.Build.props.
	exit /b 1
)
for /f "usebackq delims=" %%V in ("%SDLQUERYDIR%\version.txt") do set "SDLVERSION=%%V"
del /q "%SDLQUERYDIR%\version.txt" >nul 2>&1
rd "%SDLQUERYDIR%" >nul 2>&1

if not "%SDLVERSION%"=="2" if not "%SDLVERSION%"=="3" (
	echo ERROR: SDLVERSION must be 2 or 3.
	exit /b 1
)
echo SDL version selected for packaging: %SDLVERSION%

Echo --------------------------------------------------------------------
Echo PHASE 1: Copying exe and configuration files to the right destination
Echo --------------------------------------------------------------------
Echo ********************************************************************
Echo 1.1: Common Things
Echo ********************************************************************
Echo Exe files...
COPY .\exe\x86\RConsole.exe .\monitors\RConsole\ /Y
COPY .\exe\x86\RConsoleD.exe .\monitors\RConsole\ /Y
COPY .\exe\x86\Test6500.exe .\tests\Test6500\ /Y
COPY .\exe\x86\Test6500D.exe .\tests\Test6500\ /Y
COPY .\exe\x86\TestZ80.exe .\tests\TestZ80\ /Y
COPY .\exe\x86\TestZ80D.exe .\tests\TestZ80\ /Y
COPY .\exe\x86\TestInstZ80.exe .\tests\TestInstZ80\ /Y
COPY .\exe\x86\TestInstZ80D.exe .\tests\TestInstZ80\ /Y
COPY .\exe\x86\TestInst6500.exe .\tests\TestInst6500\ /Y
COPY .\exe\x86\TestInst6500D.exe .\tests\TestInst6500\ /Y
COPY .\exe\x86\TestCPU.exe .\tests\TestCPU\ /Y
COPY .\exe\x86\TestCPUD.exe .\tests\TestCPU\ /Y
COPY .\exe\x86\6500Compiler.exe .\compilers\6500Compiler\ /Y
COPY .\exe\x86\6500CompilerD.exe .\compilers\6500Compiler\ /Y
COPY .\exe\x86\Z80Compiler.exe .\compilers\Z80Compiler\ /Y
COPY .\exe\x86\Z80CompilerD.exe .\compilers\Z80Compiler\ /Y
Echo Configuration files...
DEL  .\compilers\6500Compiler\*.fmt
DEL  .\compilers\Z80Compiler\*.fmt
DEL  .\monitors\RConsole\*.fmt
DEL  .\monitors\RConsole\*.hlp
DEL  .\monitors\RConsole\*.ps
COPY .\projects\ASSEMBLER\*.fmt .\compilers\6500Compiler\ /Y
COPY .\projects\ASSEMBLER\*.fmt .\compilers\Z80Compiler\ /Y
COPY .\projects\CORE\*.fmt .\monitors\RConsole\ /Y
COPY .\projects\CORE\*.hlp .\monitors\RConsole\ /Y
COPY .\projects\CORE\*.ps .\monitors\RConsole\ /Y
Echo ********************************************************************
Echo ********************************************************************
Echo 1.2: C64
Echo ********************************************************************
Echo Exe files...
COPY .\exe\x86\C64Emulator.exe .\emulators\C64Emulator\ /Y
COPY .\exe\x86\C64EmulatorD.exe .\emulators\C64Emulator\ /Y
COPY .\exe\x86\C64EmulatorC.exe .\emulators\C64EmulatorC\ /Y
COPY .\exe\x86\C64EmulatorCD.exe .\emulators\C64EmulatorC\ /Y
COPY .\exe\x86\R64Console.exe .\monitors\R64Console\ /Y
COPY .\exe\x86\R64ConsoleD.exe .\monitors\R64Console\ /Y
Echo Configuration files...
DEL  .\emulators\C64Emulator\*.fmt
DEL  .\emulators\C64EmulatorC\*.fmt
DEL  .\monitors\R64Console\*.fmt
DEL  .\monitors\R64Console\*.def
DEL  .\emulators\C64Emulator\*.hlp
DEL  .\emulators\C64EmulatorC\*.hlp
DEL  .\monitors\R64Console\*.hlp
COPY .\projects\C64\*.fmt .\emulators\C64Emulator\ /Y
DEL .\emulators\C64Emulator\C64RConsole.fmt
COPY .\projects\C64\*.fmt .\emulators\C64EmulatorC\ /Y
DEL .\emulators\C64EmulatorC\C64RConsole.fmt
COPY .\projects\C64\*.fmt .\monitors\R64Console\ /Y
DEL .\monitors\R64Console\C64.fmt
COPY .\projects\C64\*.def .\monitors\R64Console\ /Y
COPY .\projects\C64\*.hlp .\emulators\C64EmulatorC\ /Y
DEL .\emulators\C64EmulatorC\C64RConsole.hlp
COPY .\projects\C64\*.hlp .\monitors\R64Console\ /Y
DEL .\monitors\R64Console\C64.hlp
COPY .\projects\COMMODORE\*.fmt .\emulators\C64EmulatorC\ /Y
COPY .\projects\COMMODORE\*.fmt .\emulators\C64Emulator\ /Y
COPY .\projects\COMMODORE\*.fmt .\monitors\R64Console\ /Y
COPY .\projects\COMMODORE\*.hlp .\emulators\C64EmulatorC\ /Y
COPY .\projects\COMMODORE\*.hlp .\monitors\R64Console\ /Y
COPY .\projects\COMMODORE\*.ps .\emulators\C64EmulatorC\ /Y
COPY .\projects\COMMODORE\*.ps .\emulators\C64Emulator\ /Y
COPY .\projects\COMMODORE\*.ps .\monitors\R64Console\ /Y
COPY .\projects\CONSOLE\*.fmt .\emulators\C64EmulatorC\ /Y
COPY .\projects\CONSOLE\*.hlp .\emulators\C64EmulatorC\ /Y
COPY .\projects\CORE\*.fmt .\emulators\C64EmulatorC\ /Y
COPY .\projects\CORE\*.fmt .\emulators\C64Emulator\ /Y
COPY .\projects\CORE\*.fmt .\monitors\R64Console\ /Y
COPY .\projects\CORE\*.hlp .\emulators\C64EmulatorC\ /Y
COPY .\projects\CORE\*.hlp .\emulators\C64Emulator\ /Y
COPY .\projects\CORE\*.hlp .\monitors\R64Console\ /Y
COPY .\projects\CORE\*.ps .\emulators\C64EmulatorC\ /Y
COPY .\projects\CORE\*.ps .\emulators\C64Emulator\ /Y
COPY .\projects\CORE\*.ps .\monitors\R64Console\ /Y
Echo C64EmulatorQt files...
if not exist ".\emulators\C64EmulatorQt\bios\" (
	MKDIR ".\emulators\C64EmulatorQt\bios" || exit /b 1
)
if not exist ".\emulators\C64EmulatorQt\platforms\" (
	MKDIR ".\emulators\C64EmulatorQt\platforms" || exit /b 1
)
COPY .\exe\x86\C64EmulatorQt.exe .\emulators\C64EmulatorQt\ /Y || exit /b 1
COPY .\emulators\C64Commons\bios\*.* .\emulators\C64EmulatorQt\bios\ /Y || exit /b 1
COPY .\projects\C64\C64.fmt .\emulators\C64EmulatorQt\ /Y || exit /b 1
COPY .\projects\C64\C64.hlp .\emulators\C64EmulatorQt\ /Y || exit /b 1
COPY .\docs\C64Data\C64Emulator_UserGuide.docx .\emulators\C64EmulatorQt\ /Y || exit /b 1
COPY .\projects\C64\console.def .\emulators\C64EmulatorQt\ /Y || exit /b 1
COPY .\projects\COMMODORE\*.fmt .\emulators\C64EmulatorQt\ /Y || exit /b 1
COPY .\projects\COMMODORE\*.hlp .\emulators\C64EmulatorQt\ /Y || exit /b 1
COPY .\projects\COMMODORE\*.ps .\emulators\C64EmulatorQt\ /Y || exit /b 1
COPY .\projects\CONSOLE\*.fmt .\emulators\C64EmulatorQt\ /Y || exit /b 1
COPY .\projects\CONSOLE\*.hlp .\emulators\C64EmulatorQt\ /Y || exit /b 1
COPY .\projects\CORE\*.fmt .\emulators\C64EmulatorQt\ /Y || exit /b 1
COPY .\projects\CORE\*.hlp .\emulators\C64EmulatorQt\ /Y || exit /b 1
COPY .\projects\CORE\*.ps .\emulators\C64EmulatorQt\ /Y || exit /b 1
COPY .\projects\ASSEMBLER\blkFormatter.fmt .\emulators\C64EmulatorQt\ /Y || exit /b 1
COPY ..\commonlibs\RakNet_VS2008_DLL_Release_Win32.dll .\emulators\C64EmulatorQt\ /Y || exit /b 1
COPY ..\commonlibs\Qt5Win32\Qt5Core.dll .\emulators\C64EmulatorQt\ /Y || exit /b 1
COPY ..\commonlibs\Qt5Win32\Qt5Gui.dll .\emulators\C64EmulatorQt\ /Y || exit /b 1
COPY ..\commonlibs\Qt5Win32\Qt5Widgets.dll .\emulators\C64EmulatorQt\ /Y || exit /b 1
COPY ..\commonlibs\Qt5Win32\platforms\qwindows.dll .\emulators\C64EmulatorQt\platforms\ /Y || exit /b 1
COPY .\setups\C64\qt.conf .\emulators\C64EmulatorQt\ /Y || exit /b 1
COPY .\setups\Commons\vc_redist.x86.exe .\emulators\C64EmulatorQt\ /Y || exit /b 1
if "%SDLVERSION%"=="2" (
	COPY ..\commonlibs\SDL2.dll .\emulators\C64EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL2_gfx.dll .\emulators\C64EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL2_image.dll .\emulators\C64EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL2_mixer.dll .\emulators\C64EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL2_ttf.dll .\emulators\C64EmulatorQt\ /Y || exit /b 1
) else (
	COPY ..\commonlibs\SDL3.dll .\emulators\C64EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL3_gfx.dll .\emulators\C64EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL3_image.dll .\emulators\C64EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL3_mixer.dll .\emulators\C64EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL3_ttf.dll .\emulators\C64EmulatorQt\ /Y || exit /b 1
)
Echo ********************************************************************
Echo ********************************************************************
Echo 1.3: VIC20
Echo ********************************************************************
Echo Exe files...
COPY .\exe\x86\VIC20Emulator.exe .\emulators\VIC20Emulator\ /Y
COPY .\exe\x86\VIC20EmulatorD.exe .\emulators\VIC20Emulator\ /Y
COPY .\exe\x86\VIC20EmulatorC.exe .\emulators\VIC20EmulatorC\ /Y
COPY .\exe\x86\VIC20EmulatorCD.exe .\emulators\VIC20EmulatorC\ /Y
COPY .\exe\x86\RVIC20Console.exe .\monitors\RVIC20Console\ /Y
COPY .\exe\x86\RVIC20ConsoleD.exe .\monitors\RVIC20Console\ /Y
COPY .\exe\x86\VIC20CRTGenerator.exe .\projects\VIC20CRTGenerator\ /Y
COPY .\exe\x86\VIC20CRTGeneratorD.exe .\projects\VIC20CRTGenerator\ /Y
Echo Configuration files...
DEL  .\emulators\VIC20Emulator\*.fmt
DEL  .\emulators\VIC20EmulatorC\*.fmt
DEL  .\monitors\RVIC20Console\*.fmt
DEL  .\monitors\RVIC20Console\*.def
DEL  .\emulators\VIC20Emulator\*.hlp
DEL  .\emulators\VIC20EmulatorC\*.hlp
DEL  .\monitors\RVIC20Console\*.hlp
COPY .\projects\VIC20\*.fmt .\emulators\VIC20Emulator\ /Y
DEL .\emulators\VIC20Emulator\VIC20RConsole.fmt
COPY .\projects\VIC20\*.fmt .\emulators\VIC20EmulatorC\ /Y
DEL .\emulators\VIC20EmulatorC\VIC20RConsole.fmt
COPY .\projects\VIC20\*.fmt .\monitors\RVIC20Console\ /Y
DEL .\monitors\RVIC20Console\VIC20.fmt
COPY .\projects\VIC20\*.def .\emulators\VIC20EmulatorC\ /Y
COPY .\projects\VIC20\*.hlp .\emulators\VIC20EmulatorC\ /Y
DEL .\emulators\VIC20EmulatorC\VIC20RConsole.hlp
COPY .\projects\VIC20\*.hlp .\monitors\RVIC20Console\ /Y
DEL .\monitors\RVIC20Console\VIC20.hlp
COPY .\projects\COMMODORE\*.fmt .\emulators\VIC20EmulatorC\ /Y
COPY .\projects\COMMODORE\*.fmt .\emulators\VIC20Emulator\ /Y
COPY .\projects\COMMODORE\*.fmt .\monitors\RVIC20Console\ /Y
COPY .\projects\COMMODORE\*.hlp .\emulators\VIC20EmulatorC\ /Y
COPY .\projects\COMMODORE\*.hlp .\monitors\RVIC20Console\ /Y
COPY .\projects\COMMODORE\*.ps .\emulators\VIC20EmulatorC\ /Y
COPY .\projects\COMMODORE\*.ps .\emulators\VIC20Emulator\ /Y
COPY .\projects\COMMODORE\*.ps .\monitors\RVIC20Console\ /Y
COPY .\projects\CONSOLE\*.fmt .\emulators\VIC20EmulatorC\ /Y
COPY .\projects\CONSOLE\*.hlp .\emulators\VIC20EmulatorC\ /Y
COPY .\projects\CORE\*.fmt .\emulators\VIC20EmulatorC\ /Y
COPY .\projects\CORE\*.fmt .\emulators\VIC20Emulator\ /Y
COPY .\projects\CORE\*.fmt .\monitors\RVIC20Console\ /Y
COPY .\projects\CORE\*.hlp .\emulators\VIC20EmulatorC\ /Y
COPY .\projects\CORE\*.hlp .\emulators\VIC20Emulator\ /Y
COPY .\projects\CORE\*.hlp .\monitors\RVIC20Console\ /Y
COPY .\projects\CORE\*.ps .\emulators\VIC20EmulatorC\ /Y
COPY .\projects\CORE\*.ps .\emulators\VIC20Emulator\ /Y
COPY .\projects\CORE\*.ps .\monitors\RVIC20Console\ /Y
Echo VIC20EmulatorQt files...
if not exist ".\emulators\VIC20EmulatorQt\bios\" (
	MKDIR ".\emulators\VIC20EmulatorQt\bios" || exit /b 1
)
if not exist ".\emulators\VIC20EmulatorQt\platforms\" (
	MKDIR ".\emulators\VIC20EmulatorQt\platforms" || exit /b 1
)
COPY .\exe\x86\VIC20EmulatorQt.exe .\emulators\VIC20EmulatorQt\ /Y || exit /b 1
COPY .\emulators\VIC20Commons\bios\*.* .\emulators\VIC20EmulatorQt\bios\ /Y || exit /b 1
COPY .\projects\VIC20\VIC20.fmt .\emulators\VIC20EmulatorQt\ /Y || exit /b 1
COPY .\projects\VIC20\VIC20.hlp .\emulators\VIC20EmulatorQt\ /Y || exit /b 1
COPY .\docs\VIC20Data\VIC20Emulator_UserGuide.docx .\emulators\VIC20EmulatorQt\ /Y || exit /b 1
COPY .\projects\VIC20\console.def .\emulators\VIC20EmulatorQt\ /Y || exit /b 1
COPY .\projects\COMMODORE\*.fmt .\emulators\VIC20EmulatorQt\ /Y || exit /b 1
COPY .\projects\COMMODORE\*.hlp .\emulators\VIC20EmulatorQt\ /Y || exit /b 1
COPY .\projects\COMMODORE\*.ps .\emulators\VIC20EmulatorQt\ /Y || exit /b 1
COPY .\projects\CONSOLE\*.fmt .\emulators\VIC20EmulatorQt\ /Y || exit /b 1
COPY .\projects\CONSOLE\*.hlp .\emulators\VIC20EmulatorQt\ /Y || exit /b 1
COPY .\projects\CORE\*.fmt .\emulators\VIC20EmulatorQt\ /Y || exit /b 1
COPY .\projects\CORE\*.hlp .\emulators\VIC20EmulatorQt\ /Y || exit /b 1
COPY .\projects\CORE\*.ps .\emulators\VIC20EmulatorQt\ /Y || exit /b 1
COPY .\projects\ASSEMBLER\blkFormatter.fmt .\emulators\VIC20EmulatorQt\ /Y || exit /b 1
COPY ..\commonlibs\RakNet_VS2008_DLL_Release_Win32.dll .\emulators\VIC20EmulatorQt\ /Y || exit /b 1
COPY ..\commonlibs\Qt5Win32\Qt5Core.dll .\emulators\VIC20EmulatorQt\ /Y || exit /b 1
COPY ..\commonlibs\Qt5Win32\Qt5Gui.dll .\emulators\VIC20EmulatorQt\ /Y || exit /b 1
COPY ..\commonlibs\Qt5Win32\Qt5Widgets.dll .\emulators\VIC20EmulatorQt\ /Y || exit /b 1
COPY ..\commonlibs\Qt5Win32\platforms\qwindows.dll .\emulators\VIC20EmulatorQt\platforms\ /Y || exit /b 1
if not exist ".\emulators\VIC20EmulatorQt\qt.conf" (
	(
		echo [Paths]
		echo Prefix=.
		echo Plugins=.
	) > ".\emulators\VIC20EmulatorQt\qt.conf" || exit /b 1
)
COPY .\setups\Commons\vc_redist.x86.exe .\emulators\VIC20EmulatorQt\ /Y || exit /b 1
if "%SDLVERSION%"=="2" (
	COPY ..\commonlibs\SDL2.dll .\emulators\VIC20EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL2_gfx.dll .\emulators\VIC20EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL2_image.dll .\emulators\VIC20EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL2_mixer.dll .\emulators\VIC20EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL2_ttf.dll .\emulators\VIC20EmulatorQt\ /Y || exit /b 1
) else (
	COPY ..\commonlibs\SDL3.dll .\emulators\VIC20EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL3_gfx.dll .\emulators\VIC20EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL3_image.dll .\emulators\VIC20EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL3_mixer.dll .\emulators\VIC20EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL3_ttf.dll .\emulators\VIC20EmulatorQt\ /Y || exit /b 1
)
Echo ********************************************************************
Echo ********************************************************************
Echo 1.4: 264 Series
Echo ********************************************************************
Echo Exe files...
COPY .\exe\x86\C264Emulator.exe .\emulators\C264Emulator\ /Y
COPY .\exe\x86\C264EmulatorD.exe .\emulators\C264Emulator\ /Y
COPY .\exe\x86\C264EmulatorC.exe .\emulators\C264EmulatorC\ /Y
COPY .\exe\x86\C264EmulatorCD.exe .\emulators\C264EmulatorC\ /Y
COPY .\exe\x86\R264Console.exe .\monitors\R264Console\ /Y
COPY .\exe\x86\R264ConsoleD.exe .\monitors\R264Console\ /Y
Echo Configuration files...
DEL  .\emulators\C264Emulator\*.fmt
DEL  .\emulators\C264EmulatorC\*.fmt
DEL  .\monitors\R264Console\*.fmt
DEL  .\monitors\R264Console\*.def
DEL  .\emulators\C264Emulator\*.hlp
DEL  .\emulators\C264EmulatorC\*.hlp
DEL  .\monitors\R264Console\*.hlp
COPY .\projects\C264\*.fmt .\emulators\C264Emulator\ /Y
DEL .\emulators\C264Emulator\C264RConsole.fmt
COPY .\projects\C264\*.fmt .\emulators\C264EmulatorC\ /Y
DEL .\emulators\C264EmulatorC\C264RConsole.fmt
COPY .\projects\C264\*.fmt .\monitors\R264Console\ /Y
DEL .\monitors\R264Console\C264.fmt
COPY .\projects\C264\*.def .\emulators\C264EmulatorC\ /Y
COPY .\projects\C264\*.hlp .\emulators\C264EmulatorC\ /Y
DEL .\emulators\C264EmulatorC\C264RConsole.hlp
COPY .\projects\C264\*.hlp .\monitors\R264Console\ /Y
DEL .\monitors\R264Console\C264.hlp
COPY .\projects\COMMODORE\*.fmt .\emulators\C264EmulatorC\ /Y
COPY .\projects\COMMODORE\*.fmt .\emulators\C264Emulator\ /Y
COPY .\projects\COMMODORE\*.fmt .\monitors\R264Console\ /Y
COPY .\projects\COMMODORE\*.hlp .\emulators\C264EmulatorC\ /Y
COPY .\projects\COMMODORE\*.hlp .\monitors\R264Console\ /Y
COPY .\projects\COMMODORE\*.ps .\emulators\C264EmulatorC\ /Y
COPY .\projects\COMMODORE\*.ps .\emulators\C264Emulator\ /Y
COPY .\projects\COMMODORE\*.ps .\monitors\R264Console\ /Y
COPY .\projects\CONSOLE\*.fmt .\emulators\C264EmulatorC\ /Y
COPY .\projects\CONSOLE\*.hlp .\emulators\C264EmulatorC\ /Y
COPY .\projects\CORE\*.fmt .\emulators\C264EmulatorC\ /Y
COPY .\projects\CORE\*.fmt .\emulators\C264Emulator\ /Y
COPY .\projects\CORE\*.fmt .\monitors\R264Console\ /Y
COPY .\projects\CORE\*.hlp .\emulators\C264EmulatorC\ /Y
COPY .\projects\CORE\*.hlp .\emulators\C264Emulator\ /Y
COPY .\projects\CORE\*.hlp .\monitors\R264Console\ /Y
COPY .\projects\CORE\*.ps .\emulators\C264EmulatorC\ /Y
COPY .\projects\CORE\*.ps .\emulators\C264Emulator\ /Y
COPY .\projects\CORE\*.ps .\monitors\R264Console\ /Y
Echo C264EmulatorQt files...
if not exist ".\emulators\C264EmulatorQt\bios\CP4\" (
	MKDIR ".\emulators\C264EmulatorQt\bios\CP4" || exit /b 1
)
if not exist ".\emulators\C264EmulatorQt\platforms\" (
	MKDIR ".\emulators\C264EmulatorQt\platforms" || exit /b 1
)
COPY .\exe\x86\C264EmulatorQt.exe .\emulators\C264EmulatorQt\ /Y || exit /b 1
COPY .\emulators\C264Commons\bios\*.bin .\emulators\C264EmulatorQt\bios\ /Y || exit /b 1
COPY .\emulators\C264Commons\bios\CP4\*.bin .\emulators\C264EmulatorQt\bios\CP4\ /Y || exit /b 1
COPY .\projects\C264\C264.fmt .\emulators\C264EmulatorQt\ /Y || exit /b 1
COPY .\projects\C264\C264.hlp .\emulators\C264EmulatorQt\ /Y || exit /b 1
COPY .\docs\C264Data\C264Emulator_UserGuide.docx .\emulators\C264EmulatorQt\ /Y || exit /b 1
COPY .\projects\C264\console.def .\emulators\C264EmulatorQt\ /Y || exit /b 1
COPY .\projects\COMMODORE\*.fmt .\emulators\C264EmulatorQt\ /Y || exit /b 1
COPY .\projects\COMMODORE\*.hlp .\emulators\C264EmulatorQt\ /Y || exit /b 1
COPY .\projects\COMMODORE\*.ps .\emulators\C264EmulatorQt\ /Y || exit /b 1
COPY .\projects\CONSOLE\*.fmt .\emulators\C264EmulatorQt\ /Y || exit /b 1
COPY .\projects\CONSOLE\*.hlp .\emulators\C264EmulatorQt\ /Y || exit /b 1
COPY .\projects\CORE\*.fmt .\emulators\C264EmulatorQt\ /Y || exit /b 1
COPY .\projects\CORE\*.hlp .\emulators\C264EmulatorQt\ /Y || exit /b 1
COPY .\projects\CORE\*.ps .\emulators\C264EmulatorQt\ /Y || exit /b 1
COPY .\projects\ASSEMBLER\blkFormatter.fmt .\emulators\C264EmulatorQt\ /Y || exit /b 1
COPY ..\commonlibs\RakNet_VS2008_DLL_Release_Win32.dll .\emulators\C264EmulatorQt\ /Y || exit /b 1
COPY ..\commonlibs\Qt5Win32\Qt5Core.dll .\emulators\C264EmulatorQt\ /Y || exit /b 1
COPY ..\commonlibs\Qt5Win32\Qt5Gui.dll .\emulators\C264EmulatorQt\ /Y || exit /b 1
COPY ..\commonlibs\Qt5Win32\Qt5Widgets.dll .\emulators\C264EmulatorQt\ /Y || exit /b 1
COPY ..\commonlibs\Qt5Win32\platforms\qwindows.dll .\emulators\C264EmulatorQt\platforms\ /Y || exit /b 1
if not exist ".\emulators\C264EmulatorQt\qt.conf" (
	(
		echo [Paths]
		echo Prefix=.
		echo Plugins=.
	) > ".\emulators\C264EmulatorQt\qt.conf" || exit /b 1
)
COPY .\setups\Commons\vc_redist.x86.exe .\emulators\C264EmulatorQt\ /Y || exit /b 1
if "%SDLVERSION%"=="2" (
	COPY ..\commonlibs\SDL2.dll .\emulators\C264EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL2_gfx.dll .\emulators\C264EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL2_image.dll .\emulators\C264EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL2_mixer.dll .\emulators\C264EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL2_ttf.dll .\emulators\C264EmulatorQt\ /Y || exit /b 1
) else (
	COPY ..\commonlibs\SDL3.dll .\emulators\C264EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL3_gfx.dll .\emulators\C264EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL3_image.dll .\emulators\C264EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL3_mixer.dll .\emulators\C264EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL3_ttf.dll .\emulators\C264EmulatorQt\ /Y || exit /b 1
)
Echo ********************************************************************
Echo ********************************************************************
Echo 1.5: ZX81
Echo ********************************************************************
Echo Exe files...
COPY .\exe\x86\ZX81Emulator.exe .\emulators\ZX81Emulator\ /Y
COPY .\exe\x86\ZX81EmulatorD.exe .\emulators\ZX81Emulator\ /Y
COPY .\exe\x86\ZX81EmulatorC.exe .\emulators\ZX81EmulatorC\ /Y
COPY .\exe\x86\ZX81EmulatorCD.exe .\emulators\ZX81EmulatorC\ /Y
COPY .\exe\x86\RZX81Console.exe .\monitors\RZX81Console\ /Y
COPY .\exe\x86\RZX81ConsoleD.exe .\monitors\RZX81Console\ /Y
COPY .\exe\x86\ZX81CRTGenerator.exe .\projects\ZX81CRTGenerator\ /Y
COPY .\exe\x86\ZX81CRTGeneratorD.exe .\projects\ZX81CRTGenerator\ /Y
Echo Configuration files...
DEL  .\emulators\ZX81Emulator\*.fmt
DEL  .\emulators\ZX81EmulatorC\*.fmt
DEL  .\monitors\RZX81Console\*.fmt
DEL  .\monitors\RZX81Console\*.def
DEL  .\emulators\ZX81Emulator\*.hlp
DEL  .\emulators\ZX81EmulatorC\*.hlp
DEL  .\monitors\RZX81Console\*.hlp
DEL  .\emulators\ZX81Emulator\ZX80SysVars.txt
DEL  .\emulators\ZX81Emulator\ZX81SysVars.txt
DEL  .\emulators\ZX81EmulatorC\ZX80SysVars.txt
DEL  .\emulators\ZX81EmulatorC\ZX81SysVars.txt
COPY .\projects\ZX81\*.fmt .\emulators\ZX81Emulator\ /Y
COPY .\projects\ZX81\ZX80SysVars.txt .\emulators\ZX81Emulator\ /Y
COPY .\projects\ZX81\ZX81SysVars.txt .\emulators\ZX81Emulator\ /Y
COPY .\projects\ZX81\ZX80SysVars.txt .\emulators\ZX81EmulatorC\ /Y
COPY .\projects\ZX81\ZX81SysVars.txt .\emulators\ZX81EmulatorC\ /Y
DEL .\emulators\ZX81Emulator\ZX81RConsole.fmt
COPY .\projects\ZX81\*.fmt .\emulators\ZX81EmulatorC\ /Y
DEL .\emulators\ZX81EmulatorC\ZX81RConsole.fmt
COPY .\projects\ZX81\*.fmt .\monitors\RZX81Console\ /Y
DEL .\monitors\RZX81Console\ZX81.fmt
COPY .\projects\ZX81\*.def .\emulators\ZX81EmulatorC\ /Y
COPY .\projects\ZX81\*.hlp .\emulators\ZX81EmulatorC\ /Y
DEL .\emulators\ZX81EmulatorC\ZX81RConsole.hlp
COPY .\projects\ZX81\*.hlp .\monitors\RZX81Console\ /Y
DEL .\monitors\RZX81Console\ZX81.hlp
COPY .\projects\SINCLAIR\*.fmt .\emulators\ZX81EmulatorC\ /Y
COPY .\projects\SINCLAIR\*.fmt .\emulators\ZX81Emulator\ /Y
COPY .\projects\SINCLAIR\*.fmt .\monitors\RZX81Console\ /Y
COPY .\projects\SINCLAIR\*.hlp .\emulators\ZX81EmulatorC\ /Y
COPY .\projects\SINCLAIR\*.hlp .\monitors\RZX81Console\ /Y
COPY .\projects\SINCLAIR\*.ps .\emulators\ZX81EmulatorC\ /Y
COPY .\projects\SINCLAIR\*.ps .\emulators\ZX81Emulator\ /Y
COPY .\projects\SINCLAIR\*.ps .\monitors\RZX81Console\ /Y
COPY .\projects\CONSOLE\*.fmt .\emulators\ZX81EmulatorC\ /Y
COPY .\projects\CONSOLE\*.hlp .\emulators\ZX81EmulatorC\ /Y
COPY .\projects\CORE\*.fmt .\emulators\ZX81EmulatorC\ /Y
COPY .\projects\CORE\*.fmt .\emulators\ZX81Emulator\ /Y
COPY .\projects\CORE\*.fmt .\monitors\RZX81Console\ /Y
COPY .\projects\CORE\*.hlp .\emulators\ZX81EmulatorC\ /Y
COPY .\projects\CORE\*.hlp .\emulators\ZX81Emulator\ /Y
COPY .\projects\CORE\*.hlp .\monitors\RZX81Console\ /Y
COPY .\projects\CORE\*.ps .\emulators\ZX81EmulatorC\ /Y
COPY .\projects\CORE\*.ps .\emulators\ZX81Emulator\ /Y
COPY .\projects\CORE\*.ps .\monitors\RZX81Console\ /Y
Echo ZX81EmulatorQt files...
if not exist ".\emulators\ZX81EmulatorQt\bios\" (
	MKDIR ".\emulators\ZX81EmulatorQt\bios" || exit /b 1
)
if not exist ".\emulators\ZX81EmulatorQt\platforms\" (
	MKDIR ".\emulators\ZX81EmulatorQt\platforms" || exit /b 1
)
COPY .\exe\x86\ZX81EmulatorQt.exe .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
COPY .\emulators\ZX81Commons\bios\zx80.rom .\emulators\ZX81EmulatorQt\bios\ /Y || exit /b 1
COPY .\emulators\ZX81Commons\bios\zx81_1.rom .\emulators\ZX81EmulatorQt\bios\ /Y || exit /b 1
COPY .\emulators\ZX81Commons\bios\zx81_2.rom .\emulators\ZX81EmulatorQt\bios\ /Y || exit /b 1
COPY .\emulators\ZX81Commons\bios\zx81_3.rom .\emulators\ZX81EmulatorQt\bios\ /Y || exit /b 1
COPY .\projects\ZX81\ZX81.fmt .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
COPY .\projects\ZX81\ZX81.hlp .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
COPY .\docs\ZX81Data\ZX81Emulator_UserGuide.docx .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
COPY .\projects\ZX81\console.def .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
COPY .\projects\ZX81\ZX80SysVars.txt .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
COPY .\projects\ZX81\ZX81SysVars.txt .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
COPY .\projects\SINCLAIR\*.fmt .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
COPY .\projects\SINCLAIR\*.hlp .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
COPY .\projects\SINCLAIR\*.ps .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
COPY .\projects\CONSOLE\*.fmt .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
COPY .\projects\CONSOLE\*.hlp .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
COPY .\projects\CORE\*.fmt .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
COPY .\projects\CORE\*.hlp .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
COPY .\projects\CORE\*.ps .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
COPY .\projects\ASSEMBLER\blkFormatter.fmt .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
COPY ..\commonlibs\RakNet_VS2008_DLL_Release_Win32.dll .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
COPY ..\commonlibs\Qt5Win32\Qt5Core.dll .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
COPY ..\commonlibs\Qt5Win32\Qt5Gui.dll .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
COPY ..\commonlibs\Qt5Win32\Qt5Widgets.dll .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
COPY ..\commonlibs\Qt5Win32\platforms\qwindows.dll .\emulators\ZX81EmulatorQt\platforms\ /Y || exit /b 1
COPY .\setups\ZX81\qt.conf .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
COPY .\setups\Commons\vc_redist.x86.exe .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
if "%SDLVERSION%"=="2" (
	COPY ..\commonlibs\SDL2.dll .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL2_gfx.dll .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL2_image.dll .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL2_mixer.dll .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL2_ttf.dll .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
) else (
	COPY ..\commonlibs\SDL3.dll .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL3_gfx.dll .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL3_image.dll .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL3_mixer.dll .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL3_ttf.dll .\emulators\ZX81EmulatorQt\ /Y || exit /b 1
)
Echo ********************************************************************
Echo ********************************************************************
Echo 1.6: ZXSpectrum
Echo ********************************************************************
Echo Exe files...
COPY .\exe\x86\ZXSpectrumEmulator.exe .\emulators\ZXSpectrumEmulator\ /Y
COPY .\exe\x86\ZXSpectrumEmulatorD.exe .\emulators\ZXSpectrumEmulator\ /Y
COPY .\exe\x86\ZXSpectrumEmulatorC.exe .\emulators\ZXSpectrumEmulatorC\ /Y
COPY .\exe\x86\ZXSpectrumEmulatorCD.exe .\emulators\ZXSpectrumEmulatorC\ /Y
COPY .\exe\x86\RZXSpectrumConsole.exe .\monitors\RZXSpectrumConsole\ /Y
COPY .\exe\x86\RZXSpectrumConsoleD.exe .\monitors\RZXSpectrumConsole\ /Y
COPY .\exe\x86\ZXSpectrumCRTGenerator.exe .\projects\ZXSpectrumCRTGenerator\ /Y
COPY .\exe\x86\ZXSpectrumCRTGeneratorD.exe .\projects\ZXSpectrumCRTGenerator\ /Y
Echo Configuration files...
DEL  .\emulators\ZXSpectrumEmulator\*.fmt
DEL  .\emulators\ZXSpectrumEmulatorC\*.fmt
DEL  .\monitors\RZXSpectrumConsole\*.fmt
DEL  .\monitors\RZXSpectrumConsole\*.def
DEL  .\emulators\ZXSpectrumEmulator\*.hlp
DEL  .\emulators\ZXSpectrumEmulatorC\*.hlp
DEL  .\emulators\ZXSpectrumEmulator\ZXSpectrumSysVars.txt
DEL  .\emulators\ZXSpectrumEmulatorC\ZXSpectrumSysVars.txt
COPY .\projects\ZXSpectrum\*.fmt .\emulators\ZXSpectrumEmulator\ /Y
COPY .\projects\ZXSpectrum\ZXSpectrumSysVars.txt .\emulators\ZXSpectrumEmulator\ /Y
COPY .\projects\ZXSpectrum\ZXSpectrumSysVars.txt .\emulators\ZXSpectrumEmulatorC\ /Y
DEL .\emulators\ZXSpectrumEmulator\ZXSpectrumRConsole.fmt
COPY .\projects\ZXSpectrum\*.fmt .\emulators\ZXSpectrumEmulatorC\ /Y
DEL .\emulators\ZXSpectrumEmulatorC\ZXSpectrumRConsole.fmt
COPY .\projects\ZXSpectrum\*.fmt .\monitors\RZXSpectrumConsole\ /Y
DEL .\monitors\RZXSpectrumConsole\ZXSpectrum.fmt
COPY .\projects\ZXSpectrum\*.def .\emulators\ZXSpectrumEmulatorC\ /Y
COPY .\projects\ZXSpectrum\*.hlp .\emulators\ZXSpectrumEmulatorC\ /Y
DEL .\emulators\ZXSpectrumEmulatorC\ZXSpectrumRConsole.hlp
COPY .\projects\ZXSpectrum\*.hlp .\monitors\RZXSpectrumConsole\ /Y
DEL .\monitors\RZXSpectrumConsole\ZXSpectrum.hlp
COPY .\projects\SINCLAIR\*.fmt .\emulators\ZXSpectrumEmulatorC\ /Y
COPY .\projects\SINCLAIR\*.fmt .\emulators\ZXSpectrumEmulator\ /Y
COPY .\projects\SINCLAIR\*.fmt .\monitors\RZXSpectrumConsole\ /Y
COPY .\projects\SINCLAIR\*.hlp .\emulators\ZXSpectrumEmulatorC\ /Y
COPY .\projects\SINCLAIR\*.hlp .\monitors\RZXSpectrumConsole\ /Y
COPY .\projects\SINCLAIR\*.ps .\emulators\ZXSpectrumEmulatorC\ /Y
COPY .\projects\SINCLAIR\*.ps .\emulators\ZXSpectrumEmulator\ /Y
COPY .\projects\SINCLAIR\*.ps .\monitors\RZXSpectrumConsole\ /Y
COPY .\projects\CONSOLE\*.fmt .\emulators\ZXSpectrumEmulatorC\ /Y
COPY .\projects\CONSOLE\*.hlp .\emulators\ZXSpectrumEmulatorC\ /Y
COPY .\projects\CORE\*.fmt .\emulators\ZXSpectrumEmulatorC\ /Y
COPY .\projects\CORE\*.fmt .\emulators\ZXSpectrumEmulator\ /Y
COPY .\projects\CORE\*.fmt .\monitors\RZXSpectrumConsole\ /Y
COPY .\projects\CORE\*.hlp .\emulators\ZXSpectrumEmulatorC\ /Y
COPY .\projects\CORE\*.hlp .\emulators\ZXSpectrumEmulator\ /Y
COPY .\projects\CORE\*.hlp .\monitors\RZXSpectrumConsole\ /Y
COPY .\projects\CORE\*.ps .\emulators\ZXSpectrumEmulatorC\ /Y
COPY .\projects\CORE\*.ps .\emulators\ZXSpectrumEmulator\ /Y
COPY .\projects\CORE\*.ps .\monitors\RZXSpectrumConsole\ /Y
Echo ZXSpectrumEmulatorQt files...
if not exist ".\emulators\ZXSpectrumEmulatorQt\bios\" (
	MKDIR ".\emulators\ZXSpectrumEmulatorQt\bios" || exit /b 1
)
if not exist ".\emulators\ZXSpectrumEmulatorQt\platforms\" (
	MKDIR ".\emulators\ZXSpectrumEmulatorQt\platforms" || exit /b 1
)
COPY .\exe\x86\ZXSpectrumEmulatorQt.exe .\emulators\ZXSpectrumEmulatorQt\ /Y || exit /b 1
COPY .\emulators\ZXSpectrumCommons\bios\48Standard-ENG.rom .\emulators\ZXSpectrumEmulatorQt\bios\ /Y || exit /b 1
COPY .\emulators\ZXSpectrumCommons\bios\48Standard-ESP.rom .\emulators\ZXSpectrumEmulatorQt\bios\ /Y || exit /b 1
COPY .\emulators\ZXSpectrumCommons\bios\48Standard-NOR.rom .\emulators\ZXSpectrumEmulatorQt\bios\ /Y || exit /b 1
COPY .\emulators\ZXSpectrumCommons\bios\48Standard-ARA.rom .\emulators\ZXSpectrumEmulatorQt\bios\ /Y || exit /b 1
COPY .\projects\ZXSpectrum\ZXSpectrum.fmt .\emulators\ZXSpectrumEmulatorQt\ /Y || exit /b 1
COPY .\projects\ZXSpectrum\ZXSpectrum.hlp .\emulators\ZXSpectrumEmulatorQt\ /Y || exit /b 1
COPY .\docs\ZXSpectrumData\ZXSpectrumEmulator_UserGuide.docx .\emulators\ZXSpectrumEmulatorQt\ /Y || exit /b 1
COPY .\projects\ZXSpectrum\console.def .\emulators\ZXSpectrumEmulatorQt\ /Y || exit /b 1
COPY .\projects\ZXSpectrum\ZXSpectrumSysVars.txt .\emulators\ZXSpectrumEmulatorQt\ /Y || exit /b 1
COPY .\projects\SINCLAIR\*.fmt .\emulators\ZXSpectrumEmulatorQt\ /Y || exit /b 1
COPY .\projects\SINCLAIR\*.hlp .\emulators\ZXSpectrumEmulatorQt\ /Y || exit /b 1
COPY .\projects\SINCLAIR\*.ps .\emulators\ZXSpectrumEmulatorQt\ /Y || exit /b 1
COPY .\projects\CONSOLE\*.fmt .\emulators\ZXSpectrumEmulatorQt\ /Y || exit /b 1
COPY .\projects\CONSOLE\*.hlp .\emulators\ZXSpectrumEmulatorQt\ /Y || exit /b 1
COPY .\projects\CORE\*.fmt .\emulators\ZXSpectrumEmulatorQt\ /Y || exit /b 1
COPY .\projects\CORE\*.hlp .\emulators\ZXSpectrumEmulatorQt\ /Y || exit /b 1
COPY .\projects\CORE\*.ps .\emulators\ZXSpectrumEmulatorQt\ /Y || exit /b 1
COPY .\projects\ASSEMBLER\blkFormatter.fmt .\emulators\ZXSpectrumEmulatorQt\ /Y || exit /b 1
COPY ..\commonlibs\RakNet_VS2008_DLL_Release_Win32.dll .\emulators\ZXSpectrumEmulatorQt\ /Y || exit /b 1
COPY ..\commonlibs\Qt5Win32\Qt5Core.dll .\emulators\ZXSpectrumEmulatorQt\ /Y || exit /b 1
COPY ..\commonlibs\Qt5Win32\Qt5Gui.dll .\emulators\ZXSpectrumEmulatorQt\ /Y || exit /b 1
COPY ..\commonlibs\Qt5Win32\Qt5Widgets.dll .\emulators\ZXSpectrumEmulatorQt\ /Y || exit /b 1
COPY ..\commonlibs\Qt5Win32\platforms\qwindows.dll .\emulators\ZXSpectrumEmulatorQt\platforms\ /Y || exit /b 1
COPY .\setups\ZXSpectrum\qt.conf .\emulators\ZXSpectrumEmulatorQt\ /Y || exit /b 1
COPY .\setups\Commons\vc_redist.x86.exe .\emulators\ZXSpectrumEmulatorQt\ /Y || exit /b 1
if "%SDLVERSION%"=="2" (
	COPY ..\commonlibs\SDL2.dll .\emulators\ZXSpectrumEmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL2_gfx.dll .\emulators\ZXSpectrumEmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL2_image.dll .\emulators\ZXSpectrumEmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL2_mixer.dll .\emulators\ZXSpectrumEmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL2_ttf.dll .\emulators\ZXSpectrumEmulatorQt\ /Y || exit /b 1
) else (
	COPY ..\commonlibs\SDL3.dll .\emulators\ZXSpectrumEmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL3_gfx.dll .\emulators\ZXSpectrumEmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL3_image.dll .\emulators\ZXSpectrumEmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL3_mixer.dll .\emulators\ZXSpectrumEmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL3_ttf.dll .\emulators\ZXSpectrumEmulatorQt\ /Y || exit /b 1
)
Echo ********************************************************************
Echo ********************************************************************
Echo 1.7: MSX
Echo ********************************************************************
Echo Exe files...
COPY .\exe\x86\MSXEmulator.exe .\emulators\MSXEmulator\ /Y
COPY .\exe\x86\MSXEmulatorD.exe .\emulators\MSXEmulator\ /Y
COPY .\exe\x86\MSXEmulatorC.exe .\emulators\MSXEmulatorC\ /Y
COPY .\exe\x86\MSXEmulatorCD.exe .\emulators\MSXEmulatorC\ /Y
COPY .\exe\x86\RMSXConsole.exe .\monitors\RMSXConsole\ /Y
COPY .\exe\x86\RMSXConsoleD.exe .\monitors\RMSXConsole\ /Y
if exist .\exe\x86\MSXCRTGenerator.exe COPY .\exe\x86\MSXCRTGenerator.exe .\projects\MSXCRTGenerator\ /Y
if exist .\exe\x86\MSXCRTGeneratorD.exe COPY .\exe\x86\MSXCRTGeneratorD.exe .\projects\MSXCRTGenerator\ /Y
Echo Configuration files...
DEL  .\emulators\MSXEmulator\*.fmt
DEL  .\emulators\MSXEmulatorC\*.fmt
DEL  .\monitors\RMSXConsole\*.fmt
DEL  .\monitors\RMSXConsole\*.def
DEL  .\emulators\MSXEmulator\*.hlp
DEL  .\emulators\MSXEmulatorC\*.hlp
DEL  .\emulators\MSXEmulator\MSXSysVars.txt
DEL  .\emulators\MSXEmulatorC\MSXSysVars.txt
COPY .\projects\MSX\*.fmt .\emulators\MSXEmulator\ /Y
COPY .\projects\MSX\MSXSysVars.txt .\emulators\MSXEmulator\ /Y
COPY .\projects\MSX\MSXSysVars.txt .\emulators\MSXEmulatorC\ /Y
DEL .\emulators\MSXEmulator\MSXRConsole.fmt
COPY .\projects\MSX\*.fmt .\emulators\MSXEmulatorC\ /Y
DEL .\emulators\MSXEmulatorC\MSXRConsole.fmt
COPY .\projects\MSX\*.fmt .\monitors\RMSXConsole\ /Y
DEL .\monitors\RMSXConsole\MSX.fmt
COPY .\projects\MSX\*.def .\emulators\MSXEmulatorC\ /Y
COPY .\projects\MSX\*.hlp .\emulators\MSXEmulatorC\ /Y
DEL .\emulators\MSXEmulatorC\MSXRConsole.hlp
COPY .\projects\MSX\*.hlp .\monitors\RMSXConsole\ /Y
DEL .\monitors\RMSXConsole\MSX.hlp
COPY .\projects\TEXASINSTRUMENTS\*.fmt .\emulators\MSXEmulatorC\ /Y
COPY .\projects\TEXASINSTRUMENTS\*.fmt .\emulators\MSXEmulator\ /Y
COPY .\projects\TEXASINSTRUMENTS\*.fmt .\monitors\RMSXConsole\ /Y
COPY .\projects\TEXASINSTRUMENTS\*.hlp .\emulators\MSXEmulatorC\ /Y
COPY .\projects\TEXASINSTRUMENTS\*.hlp .\monitors\RMSXConsole\ /Y
COPY .\projects\GENERALINSTRUMENTS\*.fmt .\emulators\MSXEmulatorC\ /Y
COPY .\projects\GENERALINSTRUMENTS\*.fmt .\emulators\MSXEmulator\ /Y
COPY .\projects\GENERALINSTRUMENTS\*.fmt .\monitors\RMSXConsole\ /Y
COPY .\projects\GENERALINSTRUMENTS\*.hlp .\emulators\MSXEmulatorC\ /Y
COPY .\projects\GENERALINSTRUMENTS\*.hlp .\monitors\RMSXConsole\ /Y
COPY .\projects\CONSOLE\*.fmt .\emulators\MSXEmulatorC\ /Y
COPY .\projects\CONSOLE\*.hlp .\emulators\MSXEmulatorC\ /Y
COPY .\projects\CORE\*.fmt .\emulators\MSXEmulatorC\ /Y
COPY .\projects\CORE\*.fmt .\emulators\MSXEmulator\ /Y
COPY .\projects\CORE\*.fmt .\monitors\RMSXConsole\ /Y
COPY .\projects\CORE\*.hlp .\emulators\MSXEmulatorC\ /Y
COPY .\projects\CORE\*.hlp .\emulators\MSXEmulator\ /Y
COPY .\projects\CORE\*.hlp .\monitors\RMSXConsole\ /Y
COPY .\projects\CORE\*.ps .\emulators\MSXEmulatorC\ /Y
COPY .\projects\CORE\*.ps .\emulators\MSXEmulator\ /Y
COPY .\projects\CORE\*.ps .\monitors\RMSXConsole\ /Y
if not exist ".\emulators\MSXEmulator\bios\" (
	MKDIR ".\emulators\MSXEmulator\bios" || exit /b 1
)
COPY .\emulators\MSXCommons\bios\*.rom .\emulators\MSXEmulator\bios\ /Y || exit /b 1
if not exist ".\emulators\MSXEmulatorC\bios\" (
	MKDIR ".\emulators\MSXEmulatorC\bios" || exit /b 1
)
COPY .\emulators\MSXCommons\bios\*.rom .\emulators\MSXEmulatorC\bios\ /Y || exit /b 1
Echo MSXEmulatorQt files...
if not exist ".\emulators\MSXEmulatorQt\bios\" (
	MKDIR ".\emulators\MSXEmulatorQt\bios" || exit /b 1
)
if not exist ".\emulators\MSXEmulatorQt\platforms\" (
	MKDIR ".\emulators\MSXEmulatorQt\platforms" || exit /b 1
)
COPY .\exe\x86\MSXEmulatorQt.exe .\emulators\MSXEmulatorQt\ /Y || exit /b 1
COPY .\emulators\MSXCommons\bios\*.rom .\emulators\MSXEmulatorQt\bios\ /Y || exit /b 1
COPY .\projects\MSX\MSX.fmt .\emulators\MSXEmulatorQt\ /Y || exit /b 1
COPY .\projects\MSX\MSX.hlp .\emulators\MSXEmulatorQt\ /Y || exit /b 1
COPY .\docs\MSXData\MSXEmulator_UserGuide.docx .\emulators\MSXEmulatorQt\ /Y || exit /b 1
COPY .\projects\MSX\console.def .\emulators\MSXEmulatorQt\ /Y || exit /b 1
COPY .\projects\MSX\MSXSysVars.txt .\emulators\MSXEmulatorQt\ /Y || exit /b 1
COPY .\projects\TEXASINSTRUMENTS\*.fmt .\emulators\MSXEmulatorQt\ /Y || exit /b 1
COPY .\projects\TEXASINSTRUMENTS\*.hlp .\emulators\MSXEmulatorQt\ /Y || exit /b 1
COPY .\projects\GENERALINSTRUMENTS\*.fmt .\emulators\MSXEmulatorQt\ /Y || exit /b 1
COPY .\projects\GENERALINSTRUMENTS\*.hlp .\emulators\MSXEmulatorQt\ /Y || exit /b 1
COPY .\projects\CONSOLE\*.fmt .\emulators\MSXEmulatorQt\ /Y || exit /b 1
COPY .\projects\CONSOLE\*.hlp .\emulators\MSXEmulatorQt\ /Y || exit /b 1
COPY .\projects\CORE\*.fmt .\emulators\MSXEmulatorQt\ /Y || exit /b 1
COPY .\projects\CORE\*.hlp .\emulators\MSXEmulatorQt\ /Y || exit /b 1
COPY .\projects\CORE\*.ps .\emulators\MSXEmulatorQt\ /Y || exit /b 1
COPY .\projects\ASSEMBLER\blkFormatter.fmt .\emulators\MSXEmulatorQt\ /Y || exit /b 1
COPY ..\commonlibs\RakNet_VS2008_DLL_Release_Win32.dll .\emulators\MSXEmulatorQt\ /Y || exit /b 1
COPY ..\commonlibs\Qt5Win32\Qt5Core.dll .\emulators\MSXEmulatorQt\ /Y || exit /b 1
COPY ..\commonlibs\Qt5Win32\Qt5Gui.dll .\emulators\MSXEmulatorQt\ /Y || exit /b 1
COPY ..\commonlibs\Qt5Win32\Qt5Widgets.dll .\emulators\MSXEmulatorQt\ /Y || exit /b 1
COPY ..\commonlibs\Qt5Win32\platforms\qwindows.dll .\emulators\MSXEmulatorQt\platforms\ /Y || exit /b 1
COPY .\setups\MSX\qt.conf .\emulators\MSXEmulatorQt\ /Y || exit /b 1
COPY .\setups\Commons\vc_redist.x86.exe .\emulators\MSXEmulatorQt\ /Y || exit /b 1
if "%SDLVERSION%"=="2" (
	COPY ..\commonlibs\SDL2.dll .\emulators\MSXEmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL2_gfx.dll .\emulators\MSXEmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL2_image.dll .\emulators\MSXEmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL2_mixer.dll .\emulators\MSXEmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL2_ttf.dll .\emulators\MSXEmulatorQt\ /Y || exit /b 1
) else (
	COPY ..\commonlibs\SDL3.dll .\emulators\MSXEmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL3_gfx.dll .\emulators\MSXEmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL3_image.dll .\emulators\MSXEmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL3_mixer.dll .\emulators\MSXEmulatorQt\ /Y || exit /b 1
	COPY ..\commonlibs\SDL3_ttf.dll .\emulators\MSXEmulatorQt\ /Y || exit /b 1
)
Echo ********************************************************************
Echo
Echo
Echo --------------------------------------------------------------------
Echo PHASE 2: Documentation 
Echo --------------------------------------------------------------------
Echo ********************************************************************
Echo 2.1: DOXY Info
Echo ********************************************************************
cd .\docs
CALL doxygen "EMULATORS Doxy Configuration"
CALL doxygen "EMULATORS Doxy Configuration No SRC"
cd ..\
Echo ********************************************************************
Echo ********************************************************************
Echo 2.2: Packageing DOCS
Echo ********************************************************************
cd .\docs
DEL .\No\html.zip /Q
CALL "C:\Program Files\7-Zip\7z.exe" a -tzip .\No\html.zip .\No\html
cd ..\
Echo ********************************************************************
Echo
Echo
Echo --------------------------------------------------------------------
Echo PHASE 3: Instalation files 
Echo --------------------------------------------------------------------
Echo ********************************************************************
Echo 3.1: C64
Echo ********************************************************************
COPY .\exe\x86\C64Emulator.exe .\setups\C64\ /Y
COPY .\exe\x86\C64EmulatorC.exe .\setups\C64\ /Y
COPY .\exe\x86\R64Console.exe .\setups\C64\ /Y
COPY .\exe\x86\6500Compiler.exe .\setups\C64\ /Y
COPY .\exe\x86\Test6500.exe .\setups\C64\ /Y
COPY .\emulators\C64Commons\bios\*.* .\setups\C64\bios\ /Y
COPY .\projects\C64\*.fmt .\setups\C64\ /Y
COPY .\projects\C64\*.hlp .\setups\C64\ /Y
COPY .\projects\C64\*.def .\setups\C64\ /Y
COPY .\projects\COMMODORE\*.fmt .\setups\C64\ /Y
COPY .\projects\COMMODORE\*.hlp .\setups\C64\ /Y
COPY .\projects\COMMODORE\*.ps .\setups\C64\ /Y
COPY .\projects\CONSOLE\*.fmt .\setups\C64\ /Y
COPY .\projects\CONSOLE\*.hlp .\setups\C64\ /Y
COPY .\projects\CORE\*.fmt .\setups\C64\ /Y
COPY .\projects\CORE\*.hlp .\setups\C64\ /Y
COPY .\projects\CORE\*.ps .\setups\C64\ /Y
COPY .\projects\ASSEMBLER\*.fmt .\setups\C64\ /Y
COPY .\docs\C64Data\C64Emulator_UserGuide.docx .\setups\C64\ /Y
COPY .\exe\x86\C64EmulatorQt.exe .\setups\C64\ /Y || exit /b 1
CALL .\setups\Commons\CopyExamples.bat C64 || exit /b 1
if "%SDLVERSION%"=="2" (
	"C:\Program files (x86)\Inno Setup 6\iscc" ".\setups\C64\C64SDL2.iss"
) else (
	"C:\Program files (x86)\Inno Setup 6\iscc" ".\setups\C64\C64SDL3.iss"
)	
Echo ********************************************************************
Echo ********************************************************************
Echo 3.2: VIC20
Echo ********************************************************************
COPY .\exe\x86\VIC20EmulatorC.exe .\setups\VIC20\ /Y
COPY .\exe\x86\VIC20Emulator.exe .\setups\VIC20\ /Y
COPY .\exe\x86\RVIC20Console.exe .\setups\VIC20\ /Y
COPY .\exe\x86\6500Compiler.exe .\setups\VIC20\ /Y
COPY .\exe\x86\Test6500.exe .\setups\VIC20\ /Y
COPY .\exe\x86\VIC20CRTGenerator.exe .\setups\VIC20\ /Y
COPY .\emulators\VIC20Commons\bios\*.* .\setups\VIC20\bios\ /Y
COPY .\projects\VIC20\*.fmt .\setups\VIC20\ /Y
COPY .\projects\VIC20\*.hlp .\setups\VIC20\ /Y
COPY .\projects\VIC20\*.def .\setups\VIC20\ /Y
COPY .\projects\COMMODORE\*.fmt .\setups\VIC20\ /Y
COPY .\projects\COMMODORE\*.hlp .\setups\VIC20\ /Y
COPY .\projects\COMMODORE\*.ps .\setups\VIC20\ /Y
COPY .\projects\CONSOLE\*.fmt .\setups\VIC20\ /Y
COPY .\projects\CONSOLE\*.hlp .\setups\VIC20\ /Y
COPY .\projects\CORE\*.fmt .\setups\VIC20\ /Y
COPY .\projects\CORE\*.hlp .\setups\VIC20\ /Y
COPY .\projects\CORE\*.ps .\setups\VIC20\ /Y
COPY .\projects\ASSEMBLER\*.fmt .\setups\VIC20\ /Y
COPY .\docs\VIC20Data\VIC20Emulator_UserGuide.docx .\setups\VIC20\ /Y
COPY .\exe\x86\VIC20EmulatorQt.exe .\setups\VIC20\ /Y || exit /b 1
CALL .\setups\Commons\CopyExamples.bat VIC20 || exit /b 1
if "%SDLVERSION%"=="2" (
	"C:\Program files (x86)\Inno Setup 6\iscc" ".\setups\VIC20\VIC20SDL2.iss"
) else (
	"C:\Program files (x86)\Inno Setup 6\iscc" ".\setups\VIC20\VIC20SDL3.iss"
)	
Echo ********************************************************************
Echo ********************************************************************
Echo 3.3: 264 Series
Echo ********************************************************************
COPY .\exe\x86\C264EmulatorC.exe .\setups\C264\ /Y
COPY .\exe\x86\C264Emulator.exe .\setups\C264\ /Y
COPY .\exe\x86\R264Console.exe .\setups\C264\ /Y
COPY .\exe\x86\6500Compiler.exe .\setups\C264\ /Y
COPY .\exe\x86\Test6500.exe .\setups\C264\ /Y
if not exist ".\setups\C264\bios\CP4\" (
	MKDIR ".\setups\C264\bios\CP4" || exit /b 1
)
COPY .\emulators\C264Commons\bios\CP4\*.bin .\setups\C264\bios\CP4\ /Y || exit /b 1
COPY .\emulators\C264Commons\bios\*.* .\setups\C264\bios\ /Y
COPY .\projects\C264\*.fmt .\setups\C264\ /Y
COPY .\projects\C264\*.hlp .\setups\C264\ /Y
COPY .\projects\C264\*.def .\setups\C264\ /Y
COPY .\projects\COMMODORE\*.fmt .\setups\C264\ /Y
COPY .\projects\COMMODORE\*.hlp .\setups\C264\ /Y
COPY .\projects\COMMODORE\*.ps .\setups\C264\ /Y
COPY .\projects\CONSOLE\*.fmt .\setups\C264\ /Y
COPY .\projects\CONSOLE\*.hlp .\setups\C264\ /Y
COPY .\projects\CORE\*.fmt .\setups\C264\ /Y
COPY .\projects\CORE\*.hlp .\setups\C264\ /Y
COPY .\projects\CORE\*.ps .\setups\C264\ /Y
COPY .\projects\ASSEMBLER\*.fmt .\setups\C264\ /Y
COPY .\docs\C264Data\C264Emulator_UserGuide.docx .\setups\C264\ /Y
COPY .\exe\x86\C264EmulatorQt.exe .\setups\C264\ /Y || exit /b 1
CALL .\setups\Commons\CopyExamples.bat C264 || exit /b 1
if "%SDLVERSION%"=="2" (
	"C:\Program files (x86)\Inno Setup 6\iscc" ".\setups\C264\C264SDL2.iss"
) else (
	"C:\Program files (x86)\Inno Setup 6\iscc" ".\setups\C264\C264SDL3.iss"
)	
Echo ********************************************************************
Echo ********************************************************************
Echo 3.4: ZX81
Echo ********************************************************************
COPY .\exe\x86\ZX81EmulatorC.exe .\setups\ZX81\ /Y
COPY .\exe\x86\ZX81Emulator.exe .\setups\ZX81\ /Y
COPY .\exe\x86\ZX81EmulatorQt.exe .\setups\ZX81\ /Y || exit /b 1
COPY .\exe\x86\RZX81Console.exe .\setups\ZX81\ /Y
COPY .\exe\x86\Z80Compiler.exe .\setups\ZX81\ /Y
COPY .\exe\x86\TestZ80.exe .\setups\ZX81\ /Y
COPY .\exe\x86\ZX81CRTGenerator.exe .\setups\ZX81\ /Y
COPY .\emulators\ZX81Commons\bios\*.* .\setups\ZX81\bios\ /Y
COPY .\projects\ZX81\*.fmt .\setups\ZX81\ /Y
COPY .\projects\ZX81\*.hlp .\setups\ZX81\ /Y
COPY .\projects\ZX81\*.def .\setups\ZX81\ /Y
COPY .\projects\SINCLAIR\*.fmt .\setups\ZX81\ /Y
COPY .\projects\SINCLAIR\*.hlp .\setups\ZX81\ /Y
COPY .\projects\SINCLAIR\*.ps .\setups\ZX81\ /Y
COPY .\projects\CONSOLE\*.fmt .\setups\ZX81\ /Y
COPY .\projects\CONSOLE\*.hlp .\setups\ZX81\ /Y
COPY .\projects\CORE\*.fmt .\setups\ZX81\ /Y
COPY .\projects\CORE\*.hlp .\setups\ZX81\ /Y
COPY .\projects\CORE\*.ps .\setups\ZX81\ /Y
COPY .\projects\ASSEMBLER\*.fmt .\setups\ZX81\ /Y
COPY .\projects\ZX81\ZX80SysVars.txt .\setups\ZX81\ /Y
COPY .\projects\ZX81\ZX81SysVars.txt .\setups\ZX81\ /Y
COPY .\docs\ZX81Data\ZX81Emulator_UserGuide.docx .\setups\ZX81\ /Y
CALL .\setups\Commons\CopyExamples.bat ZX81 || exit /b 1
if "%SDLVERSION%"=="2" (
	"C:\Program files (x86)\Inno Setup 6\iscc" ".\setups\ZX81\ZX81SDL2.iss" || exit /b 1
) else (
	"C:\Program files (x86)\Inno Setup 6\iscc" ".\setups\ZX81\ZX81SDL3.iss" || exit /b 1
)	
Echo ********************************************************************
Echo ********************************************************************
Echo 3.5: ZXSpectrum
Echo ********************************************************************
COPY .\exe\x86\ZXSpectrumEmulatorC.exe .\setups\ZXSpectrum\ /Y
COPY .\exe\x86\ZXSpectrumEmulator.exe .\setups\ZXSpectrum\ /Y
COPY .\exe\x86\ZXSpectrumEmulatorQt.exe .\setups\ZXSpectrum\ /Y || exit /b 1
COPY .\exe\x86\RZXSpectrumConsole.exe .\setups\ZXSpectrum\ /Y
COPY .\exe\x86\Z80Compiler.exe .\setups\ZXSpectrum\ /Y
COPY .\exe\x86\TestZ80.exe .\setups\ZXSpectrum\ /Y
COPY .\exe\x86\ZXSpectrumCRTGenerator.exe .\setups\ZXSpectrum\ /Y
COPY .\emulators\ZXSpectrumCommons\bios\*.* .\setups\ZXSpectrum\bios\ /Y
COPY .\projects\ZXSpectrum\*.fmt .\setups\ZXSpectrum\ /Y
COPY .\projects\ZXSpectrum\*.hlp .\setups\ZXSpectrum\ /Y
COPY .\projects\ZXSpectrum\*.def .\setups\ZXSpectrum\ /Y
COPY .\projects\SINCLAIR\*.fmt .\setups\ZXSpectrum\ /Y
COPY .\projects\SINCLAIR\*.hlp .\setups\ZXSpectrum\ /Y
COPY .\projects\SINCLAIR\*.ps .\setups\ZXSpectrum\ /Y
COPY .\projects\CONSOLE\*.fmt .\setups\ZXSpectrum\ /Y
COPY .\projects\CONSOLE\*.hlp .\setups\ZXSpectrum\ /Y
COPY .\projects\CORE\*.fmt .\setups\ZXSpectrum\ /Y
COPY .\projects\CORE\*.hlp .\setups\ZXSpectrum\ /Y
COPY .\projects\CORE\*.ps .\setups\ZXSpectrum\ /Y
COPY .\projects\ASSEMBLER\*.fmt .\setups\ZXSpectrum\ /Y
COPY .\projects\ZXSpectrum\ZXSpectrumSysVars.txt .\setups\ZXSpectrum\ /Y
COPY .\docs\ZXSpectrumData\ZXSpectrumEmulator_UserGuide.docx .\setups\ZXSpectrum\ /Y
CALL .\setups\Commons\CopyExamples.bat ZXSpectrum || exit /b 1
if "%SDLVERSION%"=="2" (
	"C:\Program files (x86)\Inno Setup 6\iscc" ".\setups\ZXSpectrum\ZXSpectrumSDL2.iss" || exit /b 1
) else (
	"C:\Program files (x86)\Inno Setup 6\iscc" ".\setups\ZXSpectrum\ZXSpectrumSDL3.iss" || exit /b 1
)	
Echo ********************************************************************
Echo ********************************************************************
Echo 3.6: MSX
Echo ********************************************************************
COPY .\exe\x86\MSXEmulatorQt.exe .\setups\MSX\ /Y || exit /b 1
COPY .\exe\x86\MSXEmulatorC.exe .\setups\MSX\ /Y || exit /b 1
COPY .\exe\x86\MSXEmulator.exe .\setups\MSX\ /Y || exit /b 1
COPY .\exe\x86\RMSXConsole.exe .\setups\MSX\ /Y || exit /b 1
COPY .\exe\x86\Z80Compiler.exe .\setups\MSX\ /Y || exit /b 1
COPY .\exe\x86\TestZ80.exe .\setups\MSX\ /Y || exit /b 1
if exist .\exe\x86\MSXCRTGenerator.exe COPY .\exe\x86\MSXCRTGenerator.exe .\setups\MSX\ /Y
if not exist ".\setups\MSX\bios\" (
	MKDIR ".\setups\MSX\bios" || exit /b 1
)
COPY .\emulators\MSXCommons\bios\*.rom .\setups\MSX\bios\ /Y || exit /b 1
COPY .\projects\MSX\*.fmt .\setups\MSX\ /Y || exit /b 1
COPY .\projects\MSX\*.hlp .\setups\MSX\ /Y || exit /b 1
COPY .\projects\MSX\*.def .\setups\MSX\ /Y || exit /b 1
COPY .\projects\TEXASINSTRUMENTS\*.fmt .\setups\MSX\ /Y || exit /b 1
COPY .\projects\TEXASINSTRUMENTS\*.hlp .\setups\MSX\ /Y || exit /b 1
COPY .\projects\GENERALINSTRUMENTS\*.fmt .\setups\MSX\ /Y || exit /b 1
COPY .\projects\GENERALINSTRUMENTS\*.hlp .\setups\MSX\ /Y || exit /b 1
COPY .\projects\CONSOLE\*.fmt .\setups\MSX\ /Y || exit /b 1
COPY .\projects\CONSOLE\*.hlp .\setups\MSX\ /Y || exit /b 1
COPY .\projects\CORE\*.fmt .\setups\MSX\ /Y || exit /b 1
COPY .\projects\CORE\*.hlp .\setups\MSX\ /Y || exit /b 1
COPY .\projects\CORE\*.ps .\setups\MSX\ /Y || exit /b 1
COPY .\projects\ASSEMBLER\*.fmt .\setups\MSX\ /Y || exit /b 1
COPY .\projects\MSX\MSXSysVars.txt .\setups\MSX\ /Y || exit /b 1
COPY .\docs\MSXData\MSXEmulator_UserGuide.docx .\setups\MSX\ /Y || exit /b 1
CALL .\setups\Commons\CopyExamples.bat MSX || exit /b 1
if "%SDLVERSION%"=="2" (
	"C:\Program files (x86)\Inno Setup 6\iscc" ".\setups\MSX\MSXSDL2.iss" || exit /b 1
) else (
	"C:\Program files (x86)\Inno Setup 6\iscc" ".\setups\MSX\MSXSDL3.iss" || exit /b 1
)	
Echo ********************************************************************
Echo
Echo
Echo Finished!
exit /b
