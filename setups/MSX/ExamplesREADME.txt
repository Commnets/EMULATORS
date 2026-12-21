MSX  /  8 installed examples
============================

Start a fresh session for each exercise. Copy files to a writable folder
before editing or saving changes.

First exercise
--------------
Open MSX Emulator Console from the desktop or Start menu. The shortcut
connects the Typewriter (10) and the program injection device (101) with
/p10,101.

Alternatively, open Command Prompt in the installation folder, one level
above Examples, and run this command for the exercise.
  MSXEmulatorC.exe /mSVI728 /p101

Once BASIC is ready, enter the following in the local console.
  LOADPERDATA 101 Examples\CAS\Arkanoid.cas

In MSX BASIC enter LOAD "CAS:",R. Wait for the loader to finish.

For a BASIC exercise, connect the Typewriter (10) in the Qt window. Use File >
Load to open Examples\KEY\ASCII.key. Wait for typing to finish and enter RUN
to see character codes.

Folder guide
------------
Each heading below is relative to Examples. In the local console, use
CONNECTPER followed by the device number to attach a device unless /p already
attached it. Use LOADPERDATA followed by the device number and file path to
mount a file. Replace the file path in a command to try another file of the
same type.

KEY (3)
  ASCII.key
  GRAPHICS1.key
  SPRITES1.key

In MSXEmulatorQt connect Typewriter 10 and choose File > Load. Select a file
and wait for typing to finish. Enter LIST to inspect it or RUN to start. ASCII
prints character codes, GRAPHICS1 draws orbiting ellipses and SPRITES1 uses a
16 by 16 sprite.

CAS (5)
  AlphaBlaster.cas
  Arkanoid.cas
  BoulderDash.cas
  AbuSimbel.cas
  DamBusters.cas

Start with Arkanoid. Keep device 101 attached while the loader reads further
blocks. The BASIC command in the first exercise applies to BASIC loaders. For
other tape types check the cassette section of the user guide.

Further help
------------
MSXEmulator_UserGuide.docx in the installation folder.
