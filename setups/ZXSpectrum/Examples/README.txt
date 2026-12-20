ZX Spectrum  /  11 installed examples
=====================================

Open Command Prompt in the installation folder, one level above Examples.
Start a fresh session for each exercise. Copy files to a writable folder
before editing or saving changes.

First exercise
--------------
In Command Prompt:
  ZXSpectrumEmulatorC.exe /w1 /p101

When BASIC is ready, enter in the local console:
  LOADPERDATA 101 Examples\TAP\3DShow.tap

In Spectrum BASIC enter LOAD "" with J, right Ctrl+P twice and Return.

For a TZX recording such as TZX\3kMusic.tzx, use the pulse device (100) in a
separate session. The KEY folder contains BASIC programs for the Typewriter
(10).

Folder guide
------------
Each heading below is relative to Examples. In the local console, use
CONNECTPER followed by the device number to attach a device unless /p already
attached it. Use LOADPERDATA followed by the device number and file path to
mount a file. Replace the file path in a command to try another file of the
same type.

KEY (2)
  HW.key
  Sprite.key

In Qt connect Typewriter 10 and use File > Load. Wait until typing stops
before entering RUN. HW prints a greeting. Sprite writes a small image
directly into screen memory.

TAP (5)
  3DShow.tap
  MagazineTape01.tap
  ManicMiner.tap
  KnightLore.tap
  AbuSimbels.tap

Use device 101 and the 48 KiB configuration (/w1) as in the first exercise.
For a magazine tape, let the menu load before selecting an item.

TZX (4)
  TEST.TZX
  SPRITE.tzx
  3kMusic.tzx
  HerbertsDummyRun.tzx

Start ZXSpectrumEmulatorC.exe /w1 /p100. Mount a recording with LOADPERDATA
100 Examples\TZX\3kMusic.tzx. Enter LOAD "" in BASIC and start playback on the
pulse device. Use 100 for recordings with nonstandard timing.

Further help
------------
ZXSpectrumEmulator_UserGuide.docx in the installation folder.
