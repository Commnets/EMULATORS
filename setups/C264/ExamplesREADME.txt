Commodore 264 series  /  21 installed examples
==============================================

Start a fresh session for each exercise. Copy files to a writable folder
before editing or saving changes.

First exercise
--------------
Open C264 Emulator Console from the desktop or Start menu. The shortcut
connects the Typewriter (10) and the program injection device (101) with
/p10,101.

Alternatively, open Command Prompt in the installation folder, one level
above Examples, and run this command for the exercise.
  C264EmulatorC.exe /mCP4 /p10

Once BASIC is ready, enter the following in the local console.
  LOADPERDATA 10 Examples\KEY\SOUND1.key
  PERCOMMAND 10 8

When typing ends, enter LIST in BASIC to inspect the program, then RUN.

Listen for the rising scale. In a fresh session, try KEY\BOXES1.KEY to draw
coloured boxes. The ASM folder contains four TED timer tests for the debugger.

Folder guide
------------
Each heading below is relative to Examples. In the local console, use
CONNECTPER followed by the device number to attach a device unless /p already
attached it. Use LOADPERDATA followed by the device number and file path to
mount a file. Replace the file path in a command to try another file of the
same type.

ASM (4)
  TESTTEDTIMERFREEZE.asm
  TESTTEDTIMERIRQ.asm
  TESTTEDTIMERLOAD.asm
  TESTTEDTIMERPHASE.asm

Run C264EmulatorC.exe /mCP4 /cExamples\ASM\TESTTEDTIMERIRQ.asm /a$1000 from
Command Prompt. Inspect $0330 after the test. Zero indicates success for IRQ,
FREEZE and LOAD. For PHASE, zero signals completion. Compare the samples at
$0331 through $0338 with the timer trace.

KEY (6)
  BOXES1.KEY
  CHARS1.key
  GRAPHIC7.key
  MULTICOLORBITMAP1.KEY
  SOUND1.key
  JOYSTICK1.key

  LOADPERDATA 10 Examples\KEY\BOXES1.KEY

Follow the SOUND1 exercise. BOXES1 draws coloured boxes, CHARS1 changes the
character set and the graphics examples use bitmap modes. Connect a joystick
for JOYSTICK1.

PRG (5)
  2048.prg
  2DMaze.prg
  100Watt.prg
  10YearsPreview.prg
  16kBytes.prg

Use injection device 101. Mount the file, enter LOAD in BASIC and use
PERCOMMAND 101 8 at the console if asked for Play. Enter RUN if needed.

  LOADPERDATA 101 Examples\PRG\2048.prg

Start with /mCP4 for the Plus/4. Try 2048 or 2DMaze first. The remaining three
files are demos.

D64 (3)
  Ace.d64
  Admiral.d64
  Adventure.d64

Connect a 1541 with CONNECTPER 215 8. After mounting the image, enter LOAD
"$",8 and LIST in BASIC to see the directory. Use LOAD "*",8,1 for the first
program and RUN if needed. Work on a copy if saving to disk.

  LOADPERDATA 215 Examples\D64\Ace.d64

TAP (3)
  HW1.TAP
  10ComputerHits3TapeA.tap
  HyperSports.tap

Use tape device 100 in a new session. Enter LOAD in BASIC, then PERCOMMAND 100
8 at the console to play. Use PERCOMMAND 100 4 to stop.

  LOADPERDATA 100 Examples\TAP\HW1.TAP

Further help
------------
C264Emulator_UserGuide.docx in the installation folder.
