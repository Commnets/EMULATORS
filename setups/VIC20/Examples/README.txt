Commodore VIC-20  /  21 installed examples
==========================================

Start a fresh session for each exercise. Copy files to a writable folder
before editing or saving changes.

First exercise
--------------
Open VIC20 Emulator Console from the desktop or Start menu. The shortcut
connects the Typewriter (10) and the program injection device (101) with
/p10,101.

Alternatively, open Command Prompt in the installation folder, one level
above Examples, and run this command for the exercise.
  VIC20EmulatorC.exe /w0 /p10

Once BASIC is ready, enter the following in the local console.
  LOADPERDATA 10 Examples\KEY\HW.key
  PERCOMMAND 10 8

When typing ends, enter LIST in BASIC to inspect the program, then RUN.

The program prints a greeting and two columns of numbers. Keep the unexpanded
configuration for PRG\Symphony.prg. Restart with /w2 for PRG\3dSpace.prg,
which uses the 8 KiB expansion.

Folder guide
------------
Each heading below is relative to Examples. In the local console, use
CONNECTPER followed by the device number to attach a device unless /p already
attached it. Use LOADPERDATA followed by the device number and file path to
mount a file. Replace the file path in a command to try another file of the
same type.

ASM (5)
  screencolors1.asm
  screencolors2.asm
  text0.asm
  text1.asm
  text2.asm

Run VIC20EmulatorC.exe /w0 /cExamples\ASM\text0.asm /a$1000 from Command
Prompt. The other text demos use $0400. Use /w1 (+3 KiB) for text1 and /w2 (+8
KiB) for text2. The screen colour examples start at $0400.

KEY (4)
  HW.key
  CHARSDOUBLE.key
  MULTICOLOR.key
  READSCAN.key

  LOADPERDATA 10 Examples\KEY\HW.key

Follow the first exercise. CHARSDOUBLE and MULTICOLOR use character graphics.
READSCAN continuously displays a raster reading. Reset before trying another
file.

PRG (5)
  3dmaze.prg
  Marathon.prg
  MonsterMaze.prg
  Symphony.prg
  3dSpace.prg

Use injection device 101. Mount the file, enter LOAD in BASIC and use
PERCOMMAND 101 8 at the console if asked for Play. Enter RUN if needed.

  LOADPERDATA 101 Examples\PRG\3dmaze.prg

Use /w0 for 3dmaze, Marathon, MonsterMaze and Symphony. Restart with /w2 (+8
KiB) for 3dSpace.

CRT (2)
  ae.crt
  AWorldAtWar.crt

Connect cartridge 203, mount the image and reset if needed. Start a fresh
session before changing cartridges.

  LOADPERDATA 203 Examples\CRT\ae.crt

D64 (3)
  Vic20Carts1A.d64
  vic20games16k-02a.d64
  vic20games16k-02b.d64

Connect a 1541 with CONNECTPER 215 8. After mounting the image, enter LOAD
"$",8 and LIST in BASIC to see the directory. Use LOAD "*",8,1 for the first
program and RUN if needed. Work on a copy if saving to disk.

  LOADPERDATA 215 Examples\D64\Vic20Carts1A.d64

Use /w3 (+16 KiB) for the two vic20games16k disks. Check the directory before
choosing a program.

TAP (2)
  vic20-base-3a.tap
  vic20-base-4.tap

Use tape device 100 in a new session. Enter LOAD in BASIC, then PERCOMMAND 100
8 at the console to play. Use PERCOMMAND 100 4 to stop.

  LOADPERDATA 100 Examples\TAP\vic20-base-3a.tap

Further help
------------
VIC20Emulator_UserGuide.docx in the installation folder.
