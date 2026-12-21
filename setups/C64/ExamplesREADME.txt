Commodore 64  /  33 installed examples
======================================

Start a fresh session for each exercise. Copy files to a writable folder
before editing or saving changes.

First exercise
--------------
Open C64 Emulator Console from the desktop or Start menu. The shortcut
connects the Typewriter (10) and the program injection device (101) with
/p10,101.

Alternatively, open Command Prompt in the installation folder, one level
above Examples, and run this command for the exercise.
  C64EmulatorC.exe /p10

Once BASIC is ready, enter the following in the local console.
  LOADPERDATA 10 Examples\KEY\HW.key
  PERCOMMAND 10 8

When typing ends, enter LIST in BASIC to inspect the program, then RUN.

The program prints a greeting and two columns of numbers. For a graphics
exercise, open ASM\sprite11.asm and locate MAIN at $0B00. The first block at
$0800 holds sprite data.

Folder guide
------------
Each heading below is relative to Examples. In the local console, use
CONNECTPER followed by the device number to attach a device unless /p already
attached it. Use LOADPERDATA followed by the device number and file path to
mount a file. Replace the file path in a command to try another file of the
same type.

ASM (5)
  screencolors1.asm
  text2.asm
  sprite11.asm
  rasterlines.asm
  testkeyboard.asm

Use /c to assemble and /a to start at the code address. For example, in
Command Prompt run C64EmulatorC.exe /cExamples\ASM\screencolors1.asm /a$C000.
Use $C000 for the colour, scrolling text and keyboard examples (press S for
the keyboard test), $1000 for rasterlines and $0B00 for sprite11. The sprite
data starts at $0800.

KEY (5)
  HW.key
  Clear.key
  music1.key
  Printer1.key
  MPS802.key

  LOADPERDATA 10 Examples\KEY\HW.key

Repeat the first exercise with the chosen file. Clear clears the screen and
music1 plays a scale. For Printer1 and MPS802 connect a serial printer at IEC
address 4 first. Use a writable output path, for example CONNECTPER 205 D:4
F:C:\Temp\printer.ps P:MPS802-PS if C:\Temp exists.

PRG (5)
  SP4.prg
  BORDER1.prg
  1BlockIntro.prg
  Ausraster.prg
  BoulderDash.prg

Use injection device 101. Mount the file, enter LOAD in BASIC and use
PERCOMMAND 101 8 at the console if asked for Play. Enter RUN if needed.

  LOADPERDATA 101 Examples\PRG\SP4.prg

CRT (5)
  Sales.crt
  battlezone.crt
  choplifter.crt
  jupiterlander.crt
  robocop2.crt

Use cartridge 203 in a fresh session. Try Sales first. Jupiter Lander uses
Ultimax and RoboCop 2 uses Ocean banking. A cartridge can require a reset
after insertion.

  LOADPERDATA 203 Examples\CRT\Sales.crt

D64 (5)
  10000Members.d64
  A0800.d64
  Aaaacid.d64
  1942.d64
  BubbleBobble.d64

Connect a 1541 with CONNECTPER 215 8. After mounting the image, enter LOAD
"$",8 and LIST in BASIC to see the directory. Use LOAD "*",8,1 for the first
program and RUN if needed. Work on a copy if saving to disk.

  LOADPERDATA 215 Examples\D64\10000Members.d64

T64 (5)
  0ldsk00l_2000.t64
  100wRevenge.t64
  12OlliLissaTunes.t64
  BombJack.t64
  Paradroid.t64

Use injection device 101 and enter LOAD in BASIC. Try 12OlliLissaTunes for
music or BombJack for a game.

  LOADPERDATA 101 Examples\T64\0ldsk00l_2000.t64

TAP (2)
  HW.tap
  HW_multiple.TAP

Use tape device 100 in a new session. Enter LOAD in BASIC, then PERCOMMAND 100
8 at the console to play. Use PERCOMMAND 100 4 to stop.

  LOADPERDATA 100 Examples\TAP\HW.tap

RAW (1)
  DATA.RAW

DATA.RAW is a sample of the framework block format for inspection. The 1530
reader accepts TAP only. Do not mount this file as a tape.

Further help
------------
C64Emulator_UserGuide.docx in the installation folder.
