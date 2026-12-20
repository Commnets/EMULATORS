ZX80 and ZX81  /  12 installed examples
=======================================

Open Command Prompt in the installation folder, one level above Examples.
Start a fresh session for each exercise. Copy files to a writable folder
before editing or saving changes.

First exercise
--------------
In Command Prompt:
  ZX81EmulatorC.exe /mZX813 /w1 /p101

When BASIC is ready, enter in the local console:
  LOADPERDATA 101 Examples\ZX81\P\3DMonsterMaze.p

In ZX81 BASIC enter LOAD "" with J, Shift+P twice and Return.

For a ZX80 session, start ZX81EmulatorC.exe /mZX80 /p101 and mount
Examples\ZX80\O\Nim.o instead. Enter LOAD with W and Return. Each model has
its own KEY\HW.key.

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
