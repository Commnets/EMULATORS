ZX80 and ZX81  /  12 installed examples
=======================================

Start a fresh session for each exercise. Copy files to a writable folder
before editing or saving changes.

First exercise
--------------
Open ZX81 Emulator Console from the desktop or Start menu. The shortcut
connects the Typewriter (10) and the program injection device (101) with
/p10,101.
This starts a ZX81 with ROM 3 and 16 KiB of RAM.

Alternatively, open Command Prompt in the installation folder, one level
above Examples, and run this command for the exercise.
  ZX81EmulatorC.exe /mZX813 /w1 /p101

Once BASIC is ready, enter the following in the local console.
  LOADPERDATA 101 Examples\ZX81\P\3DMonsterMaze.p

In ZX81 BASIC enter LOAD "" with J, Shift+P twice and Return.

Trying the ZX80
---------------
Open ZX80 Emulator Console in a fresh session. For a manual start, run
the following from the installation folder in Command Prompt.
  ZX81EmulatorC.exe /mZX80 /p101

When BASIC is ready, enter this command in the local console.
  LOADPERDATA 101 Examples\ZX80\O\Nim.o

In ZX80 BASIC, enter LOAD with W and Return. Each model has its own
KEY\HW.key.

Folder guide
------------
Each heading below is relative to Examples. In the local console, use
CONNECTPER followed by the device number to attach a device unless /p already
attached it. Use LOADPERDATA followed by the device number and file path to
mount a file. Replace the file path in a command to try another file of the
same type.

ZX80\KEY (1)
  HW.key

Choose ZX80 and connect Typewriter 10 in Qt. Use File > Load to select this
folder's HW.key. Wait for typing to finish and enter RUN in BASIC.

ZX81\KEY (1)
  HW.key

Choose ZX81 and use Typewriter 10 in Qt. Load the HW.key from this folder,
then enter RUN for a greeting and a number table.

ZX80\O (5)
  NumberGuessing.o
  Nim.o
  PingPong.o
  SimonSays.o
  SpaceIntruders.o

Start ZX81EmulatorC.exe /mZX80 /p101. In the console enter LOADPERDATA 101
Examples\ZX80\O\Nim.o. In BASIC press W and Return for LOAD. The ZX80 has 1
KiB of RAM.

ZX81\P (5)
  1KZXChess.p
  3DMonsterMaze.p
  Lightsout.p
  Mazogs.p
  Minefield.p

Use the first exercise with /w1 (16 KiB). For a smaller program try 1KZXChess.
Use RUN if the program returns to BASIC without starting.

Further help
------------
ZX81Emulator_UserGuide.docx in the installation folder.
