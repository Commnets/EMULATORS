<img align="right" src="docs/branding/argos/argos-mark.svg" width="92" alt="ARGOS">
<h1>EMULATORS</h1>

<p><strong>A C++20 framework for emulating classic computers on Windows</strong></p>

<p>Start a Commodore, Sinclair or MSX computer in BASIC, load a program from tape or disk, or stop the CPU and inspect its registers. The six emulator families share the same tools for assembly, breakpoints, memory inspection and execution tracing.</p>

<p><strong><a href="Configure.docx">Installation, configuration and first run</a></strong> · <a href="#computers">Computers and guides</a> · <a href="#start">Quick start</a> · <a href="#controls">Controls</a> · <a href="#development">Development</a></p>

<a name="computers"></a>
<h2>Computers and guides</h2>

<p>Choose a computer to see its models, keyboard shortcuts and screenshots. The executable ending in <code>EmulatorC</code> includes the local console. Each user guide includes the startup options, command reference and keyboard layout. The trace guides describe the DEBUG files. All guides are Word documents.</p>

<table>
  <thead><tr><th>Computer</th><th>Standalone and local console</th><th>Qt</th><th>Remote client</th><th>Guides</th></tr></thead>
  <tbody>
    <tr><td><a href="#c64">Commodore 64</a></td><td><code>C64Emulator</code><br><code>C64EmulatorC</code></td><td><code>C64EmulatorQt</code></td><td><code>R64Console</code></td><td><a href="docs/C64Data/C64Emulator_UserGuide.docx">User guide</a><br><a href="docs/C64Data/C64_DEBUG_File_Format.docx">Trace format</a></td></tr>
    <tr><td><a href="#vic20">Commodore VIC-20</a></td><td><code>VIC20Emulator</code><br><code>VIC20EmulatorC</code></td><td><code>VIC20EmulatorQt</code></td><td><code>RVIC20Console</code></td><td><a href="docs/VIC20Data/VIC20Emulator_UserGuide.docx">User guide</a><br><a href="docs/VIC20Data/VIC20_DEBUG_File_Format.docx">Trace format</a></td></tr>
    <tr><td><a href="#c264">Commodore 264 series</a></td><td><code>C264Emulator</code><br><code>C264EmulatorC</code></td><td><code>C264EmulatorQt</code></td><td><code>R264Console</code></td><td><a href="docs/C264Data/C264Emulator_UserGuide.docx">User guide</a><br><a href="docs/C264Data/C264_DEBUG_File_Format.docx">Trace format</a></td></tr>
    <tr><td><a href="#zx81">Sinclair ZX80 and ZX81</a></td><td><code>ZX81Emulator</code><br><code>ZX81EmulatorC</code></td><td><code>ZX81EmulatorQt</code></td><td><code>RZX81Console</code></td><td><a href="docs/ZX81Data/ZX81Emulator_UserGuide.docx">User guide</a><br><a href="docs/ZX81Data/ZX80_ZX81_DEBUG_File_Format.docx">Trace format</a></td></tr>
    <tr><td><a href="#spectrum">Sinclair ZX Spectrum</a></td><td><code>ZXSpectrumEmulator</code><br><code>ZXSpectrumEmulatorC</code></td><td><code>ZXSpectrumEmulatorQt</code></td><td><code>RZXSpectrumConsole</code></td><td><a href="docs/ZXSpectrumData/ZXSpectrumEmulator_UserGuide.docx">User guide</a><br><a href="docs/ZXSpectrumData/ZXSpectrum_DEBUG_File_Format.docx">Trace format</a></td></tr>
    <tr><td><a href="#msx">MSX1</a></td><td><code>MSXEmulator</code><br><code>MSXEmulatorC</code></td><td><code>MSXEmulatorQt</code></td><td><code>RMSXConsole</code></td><td><a href="docs/MSXData/MSXEmulator_UserGuide.docx">User guide</a><br><a href="docs/MSXData/MSX_DEBUG_File_Format.docx">Trace format</a></td></tr>
  </tbody>
</table>

<a name="start"></a>
<h2>Quick start</h2>

<p>Run the executable from its installation folder so it can find the ROMs, libraries and command files. The examples below use the C64. Pick the interface you want and use the corresponding executable from the table.</p>

<ul>
  <li><strong>Qt</strong> &mdash; Run <code>C64EmulatorQt.exe</code> for menus, device controls and a debugger. Open <strong>Help &gt; User Guide</strong> for the manual.</li>
  <li><strong>Local console</strong> &mdash; Run <code>C64EmulatorC.exe</code> to use the computer and enter emulator commands in a separate console.</li>
  <li><strong>Standalone</strong> &mdash; Run <code>C64Emulator.exe</code> for the emulated display alone. Add <code>/o</code> to accept remote commands.</li>
</ul>

<h3>Inspect a running computer</h3>

<p>For a first session, start the local console. Type these commands at the console prompt. Click the emulated display when you want to type in BASIC instead.</p>

<pre><code>HELP
STATUS
REGISTERS
MEMORY $0400 $040F
MEMORYSTR ALL
CHIPS
DEVICES
PERIPHERALS</code></pre>

<p>On the C64, the memory example reads the first 16 bytes of the default screen memory. Type <code>HELP MEMORY</code> for the command syntax.</p>

<details>
<summary><strong>Connect a remote console</strong></summary>

<p>Start the standalone emulator in one terminal. Keep it running and start the client from its own folder in a second terminal.</p>

<pre><code>C64Emulator.exe /o</code></pre>
<pre><code>R64Console.exe</code></pre>

<p>The client connects to <code>127.0.0.1:60000</code> and listens for replies on port <code>60001</code>. Enter <code>REGISTERS</code> in the client. To choose another pair of ports, restart both programs with these options.</p>

<pre><code>C64Emulator.exe /o /u61000</code></pre>
<pre><code>R64Console.exe /i127.0.0.1:61000 /p61001</code></pre>

<p>On the client, <code>/i</code> sets the destination and <code>/p</code> selects the reply port. On the emulator, those options select the language and peripherals. Commands such as <code>CONNECTPER</code> and <code>LOADPERDATA</code> require the local console. See Appendix A of each user guide for command availability.</p>

</details>

<a name="controls"></a>
<h2>Startup options and keyboard controls</h2>

<p>Use lowercase option letters and attach each value directly to its option. Run <code>C64EmulatorC.exe /h</code> for console help or <code>C64EmulatorQt.exe /h</code> for the <strong>Startup options</strong> dialog. Use <code>HELP</code> inside a command console.</p>

<table>
  <thead><tr><th>Emulator option</th><th>Purpose</th></tr></thead>
  <tbody>
    <tr><td><code>/m</code></td><td>Choose a model or ROM version where supported.</td></tr>
    <tr><td><code>/w</code></td><td>Choose a memory configuration, or the SID implementation on the C64.</td></tr>
    <tr><td><code>/i</code></td><td>Choose a supported language or ROM set.</td></tr>
    <tr><td><code>/p</code></td><td>Connect peripherals at startup. For example, <code>/p10,101</code> requests the typewriter and program injection.</td></tr>
    <tr><td><code>/n</code></td><td>Select NTSC timing where supported. PAL is the default.</td></tr>
    <tr><td><code>/b</code></td><td>Display a diagnostic grid. The color range depends on the machine.</td></tr>
    <tr><td><code>/o</code> and <code>/u</code></td><td>Enable remote commands and select the listening port on the standalone emulator.</td></tr>
  </tbody>
</table>

<p>The keyboard follows physical key positions. Punctuation labels can differ on a Spanish PC keyboard. Click the display after using a menu or dialog. Appendix C of each user guide contains the keyboard reference. Select any screenshot to open it at full size.</p>

<details>
<summary><strong>Choose a tape or program file</strong></summary>

<p>Device 100 plays tape pulses. Device 101 injects program data. Choose one device for the tape port. The file formats depend on the computer.</p>

<table>
  <thead><tr><th>Computer</th><th>Pulse playback (<code>/p100</code>)</th><th>Program injection (<code>/p101</code>)</th></tr></thead>
  <tbody>
    <tr><td>C64</td><td>TAP</td><td>T64 or PRG</td></tr>
    <tr><td>VIC-20 and 264 series</td><td>TAP</td><td>PRG</td></tr>
    <tr><td>ZX80</td><td>TZX</td><td>.o or .80</td></tr>
    <tr><td>ZX81</td><td>TZX</td><td>.p, .81 or .p81</td></tr>
    <tr><td>ZX Spectrum</td><td>TZX</td><td>TAP or TAP-compatible TZX blocks</td></tr>
    <tr><td>MSX1</td><td>—</td><td>CAS</td></tr>
  </tbody>
</table>

<p>Connecting a device leaves it ready for a file. In the local console, use <code>LOADPERDATA</code> to mount the file, then follow the loading procedure for the emulated computer. See the <a href="#msx">MSX example</a> below.</p>

</details>

<a name="c64"></a>
<h2>Commodore 64</h2>

<p>The C64 pairs VIC-II graphics with a choice of two SID implementations. Use <code>/wOWN</code> for the default ICF implementation or <code>/wSID</code> for reSID. The emulator supports Ultimax mode, cartridges, tape, 1541 drives and printers.</p>

<pre><code>C64EmulatorQt.exe /wSID /iESP
C64EmulatorC.exe /n /p101</code></pre>

<p>Use <code>VICII</code> to inspect the video chip. The available ROM sets are English, Spanish, Japanese, Swedish and Danish.</p>

<table>
  <tr>
    <td align="center"><a href="docs/C64Data/Qt-basic.png"><img src="docs/C64Data/Qt-basic.png" width="285" alt="Commodore BASIC in Qt"></a><br>Commodore BASIC in Qt</td>
    <td align="center"><a href="docs/C64Data/Picture2.png"><img src="docs/C64Data/Picture2.png" width="285" alt="Scrolling landscape"></a><br>Scrolling landscape</td>
    <td align="center"><a href="docs/C64Data/Picture4.png"><img src="docs/C64Data/Picture4.png" width="285" alt="Platform game"></a><br>Platform game</td>
  </tr>
</table>

<details>
<summary><strong>C64 keyboard and more screenshots</strong></summary>

<table>
  <thead><tr><th>PC keyboard</th><th>On the emulated computer</th></tr></thead>
  <tbody>
    <tr><td><kbd>Tab</kbd></td><td>Commodore key</td></tr>
    <tr><td><kbd>Either Ctrl</kbd></td><td>CTRL</td></tr>
    <tr><td><kbd>Left Alt</kbd></td><td>RUN/STOP</td></tr>
    <tr><td><kbd>Shift + Left Alt</kbd></td><td>Shifted RUN/STOP</td></tr>
    <tr><td><kbd>F12</kbd></td><td>RESTORE</td></tr>
    <tr><td><kbd>Home / Shift + Home</kbd></td><td>HOME / clear screen</td></tr>
    <tr><td><kbd>Backspace / Insert</kbd></td><td>Delete / insert</td></tr>
    <tr><td><kbd>Esc / Delete</kbd></td><td>Left arrow / up arrow symbols</td></tr>
    <tr><td><kbd>Shift + 2</kbd></td><td>Double quote</td></tr>
    <tr><td><kbd>[ and ]</kbd></td><td>Plus and asterisk (US key positions)</td></tr>
    <tr><td><kbd>Ñ on a Spanish keyboard</kbd></td><td>Semicolon</td></tr>
    <tr><td><kbd>F2, F4, F6, F8</kbd></td><td>Shifted F1, F3, F5, F7</td></tr>
  </tbody>
</table>

<table>
  <tr>
    <td align="center"><a href="docs/C64Data/Picture3.png"><img src="docs/C64Data/Picture3.png" width="285" alt="Space shooter title screen"></a><br>Space shooter title screen</td>
    <td align="center"><a href="docs/C64Data/Picture5.png"><img src="docs/C64Data/Picture5.png" width="285" alt="Multi-level arcade game"></a><br>Multi-level arcade game</td>
    <td align="center"><a href="docs/C64Data/Picture6.png"><img src="docs/C64Data/Picture6.png" width="285" alt="Lemmings title screen"></a><br>Lemmings title screen</td>
  </tr>
</table>

</details>

<a name="vic20"></a>
<h2>Commodore VIC-20</h2>

<p>The unexpanded VIC-20 has 5 KiB of installed RAM. Choose the expansion expected by your software before loading a program. Use <code>VICI</code> in the console to inspect the VIC-I chip.</p>

<pre><code>VIC20EmulatorQt.exe /w0 /g
VIC20EmulatorQt.exe /h
VIC20EmulatorC.exe /w0
VIC20EmulatorC.exe /w3 /p101</code></pre>

<p>In Qt, open <strong>VIC20 &gt; RAM Expansion</strong> to check or change the expansion. Save your program before confirming the restart. A loaded cartridge controls the memory map and disables this menu. Use <strong>VIC20 &gt; VIC-I...</strong> to inspect the video chip or <strong>Help &gt; User Guide</strong> to open the manual.</p>

<table>
  <thead><tr><th>Option</th><th>Added RAM</th><th>Option</th><th>Added RAM</th></tr></thead>
  <tbody>
    <tr><td><code>/w0</code></td><td>None</td><td><code>/w5</code></td><td>32 KiB</td></tr>
    <tr><td><code>/w1</code></td><td>3 KiB</td><td><code>/w6</code></td><td>11 KiB (3 + 8)</td></tr>
    <tr><td><code>/w2</code></td><td>8 KiB</td><td><code>/w7</code></td><td>19 KiB (3 + 16)</td></tr>
    <tr><td><code>/w3</code></td><td>16 KiB</td><td><code>/w8</code></td><td>27 KiB (3 + 24)</td></tr>
    <tr><td><code>/w4</code></td><td>24 KiB</td><td><code>/w9</code></td><td>35 KiB (3 + 32)</td></tr>
  </tbody>
</table>

<p><strong>Keyboard.</strong> <kbd>Tab</kbd> is the Commodore key and <kbd>Left Alt</kbd> is RUN/STOP. Use <kbd>Shift + Home</kbd> to clear the screen and <kbd>Shift + 2</kbd> for a double quote. The even function keys send the shifted odd keys.</p>

<table>
  <tr>
    <td align="center"><a href="docs/VIC20Data/Picture1.png"><img src="docs/VIC20Data/Picture1.png" width="285" alt="VIC-20 BASIC"></a><br>VIC-20 BASIC</td>
    <td align="center"><a href="docs/VIC20Data/Picture2.png"><img src="docs/VIC20Data/Picture2.png" width="285" alt="Jungle platform game"></a><br>Jungle platform game</td>
    <td align="center"><a href="docs/VIC20Data/Picture3.png"><img src="docs/VIC20Data/Picture3.png" width="285" alt="Arcade graphics"></a><br>Arcade graphics</td>
  </tr>
</table>

<a name="c264"></a>
<h2>Commodore 264 series</h2>

<p>The Commodore 16, Commodore 116 and Plus/4 use the TED chip for graphics and sound. Select the model at startup. The C16 and C116 share an implementation. The Plus/4 includes its built-in 3-plus-1 software ROMs and ignores <code>/w</code>.</p>

<table>
  <thead><tr><th>Model</th><th>Selection</th><th>Installed RAM</th></tr></thead>
  <tbody>
    <tr><td>Commodore 16</td><td><code>/mC16</code> (default)</td><td><code>/w0</code> 16 KiB · <code>/w1</code> 32 KiB · <code>/w2</code> 64 KiB</td></tr>
    <tr><td>Commodore 116</td><td><code>/mC116</code></td><td>Same RAM choices as the C16</td></tr>
    <tr><td>Commodore Plus/4</td><td><code>/mCP4</code></td><td>64 KiB</td></tr>
  </tbody>
</table>

<pre><code>C264EmulatorQt.exe /mCP4 /g
C264EmulatorQt.exe /h
C264EmulatorC.exe /mC16 /w2
C264EmulatorC.exe /mCP4</code></pre>

<p>The installed <strong>C264 Emulator Qt</strong> shortcut opens the Plus/4. Click the display to type in BASIC. Open <strong>Plus/4 &gt; TED...</strong> to inspect the chip or select <strong>TED Events</strong> to show diagnostic markers. The menu takes the name of the selected model. Open <strong>Help &gt; User Guide</strong> for the keyboard, video memory and debugger procedures.</p>

<p>In <strong>File &gt; Connect...</strong>, select two 1541 drives. In <strong>File &gt; Load...</strong>, choose the drive by its IEC address (8 or 9 by default) and mount a D64 image. Use <strong>Save As...</strong> to save a mounted disk, 1531 TAP recording or Typewriter KEY file. PRG injection and CRT cartridges support loading only.</p>

<p>In <strong>View &gt; Grid...</strong>, choose one of the 16 TED color swatches at luminance 5. Select <strong>Show Raster Interrupt Line</strong> to mark the programmed line. <strong>Devices &gt; Printers...</strong> lists connected printers by IEC address. In <strong>Devices &gt; Input &gt; Assign Joystick...</strong>, select <strong>Port 1</strong> or <strong>Port 2</strong>, or use <strong>Default</strong> to restore the original mapping.</p>

<p>Try <code>TED</code> to inspect the chip or <code>GRIDON 14 ON</code> to mark the programmed raster interrupt line. Use <code>GRIDOFF</code> to hide the grid.</p>

<p><strong>Keyboard.</strong> <kbd>Left Alt</kbd> sends RUN/STOP, <kbd>Tab</kbd> sends the Commodore key and <kbd>F8</kbd> sends the computer’s HELP key. Both Shift keys operate the same switch.</p>

<table>
  <tr>
    <td align="center"><a href="docs/C264Data/Picture1.png"><img src="docs/C264Data/Picture1.png" width="285" alt="Commodore BASIC 3.5"></a><br>Commodore BASIC 3.5</td>
    <td align="center"><a href="docs/C264Data/Picture2.png"><img src="docs/C264Data/Picture2.png" width="285" alt="20 Years graphics demo"></a><br>20 Years graphics demo</td>
    <td align="center"><a href="docs/C264Data/Picture3.png"><img src="docs/C264Data/Picture3.png" width="285" alt="Track and field game"></a><br>Track and field game</td>
  </tr>
</table>

<a name="zx81"></a>
<h2>Sinclair ZX80 and ZX81</h2>

<p>Both computers use monochrome video and PAL timing. With no model option, the emulator starts a ZX80 with a 4 KiB ROM and 1 KiB of RAM. To start a ZX81, choose one of the three 8 KiB ROM revisions.</p>

<table>
  <thead><tr><th>Selection</th><th>Computer</th><th>Memory options</th></tr></thead>
  <tbody>
    <tr><td><code>/mZX80</code></td><td>ZX80</td><td>Fixed at 1 KiB. Expansion requests are ignored.</td></tr>
    <tr><td><code>/mZX811</code>, <code>/mZX812</code>, <code>/mZX813</code></td><td>ZX81 ROM 1, 2 or 3</td><td><code>/w0</code> 1 KiB · <code>/w1</code> 16 KiB · <code>/w2</code> 16 KiB with WRX refresh reads</td></tr>
  </tbody>
</table>

<pre><code>ZX81EmulatorQt.exe /mZX80
ZX81EmulatorC.exe /mZX813 /w1 /p101</code></pre>

<p><strong>Keyboard.</strong> Either PC Shift key operates SHIFT. In ZX81 keyword mode, press <kbd>P</kbd>, <kbd>1</kbd>, then <kbd>Enter</kbd> to execute <code>PRINT 1</code>. For <code>LOAD ""</code>, press <kbd>J</kbd>, hold Shift while pressing <kbd>P</kbd> twice, release Shift and press <kbd>Enter</kbd>.</p>

<table>
  <tr>
    <td align="center"><a href="docs/ZX81Data/Qt-zx80.png"><img src="docs/ZX81Data/Qt-zx80.png" width="285" alt="ZX80 in Qt"></a><br>ZX80 in Qt</td>
    <td align="center"><a href="docs/ZX81Data/Qt-menu.png"><img src="docs/ZX81Data/Qt-menu.png" width="285" alt="ZX81 with ROM 3 in Qt"></a><br>ZX81 with ROM 3 in Qt</td>
    <td align="center"><a href="docs/ZX81Data/Picture4.png"><img src="docs/ZX81Data/Picture4.png" width="285" alt="ZX81 maze game"></a><br>ZX81 maze game</td>
  </tr>
</table>

<a name="spectrum"></a>
<h2>Sinclair ZX Spectrum</h2>

<p>The standard Spectrum model (<code>/mZXSTD</code>) starts with 16 KiB (<code>/w0</code>). Choose <code>/w1</code> for 48 KiB. The BASIC ROM options are English (<code>/iENG</code>), Spanish (<code>/iESP</code>), Nordic (<code>/iNOR</code>) and Arabic (<code>/iARA</code>).</p>

<pre><code>ZXSpectrumEmulatorQt.exe /w0
ZXSpectrumEmulatorC.exe /w1 /iESP /p101</code></pre>

<p><strong>Keyboard.</strong> Either Shift key operates CAPS SHIFT. Right Ctrl operates SYMBOL SHIFT. At the initial BASIC prompt, press <kbd>P</kbd>, <kbd>2</kbd>, <kbd>Right Ctrl + K</kbd>, <kbd>2</kbd>, then <kbd>Enter</kbd>. The Spectrum evaluates <code>PRINT 2+2</code>. Use <kbd>Right Ctrl + P</kbd> for a double quote.</p>

<table>
  <tr>
    <td align="center"><a href="docs/ZXSpectrumData/Qt-basic.png"><img src="docs/ZXSpectrumData/Qt-basic.png" width="285" alt="16K Spectrum in Qt"></a><br>16K Spectrum in Qt</td>
    <td align="center"><a href="docs/ZXSpectrumData/Picture2.png"><img src="docs/ZXSpectrumData/Picture2.png" width="285" alt="Color arcade game"></a><br>Color arcade game</td>
    <td align="center"><a href="docs/ZXSpectrumData/Picture3.png"><img src="docs/ZXSpectrumData/Picture3.png" width="285" alt="Platform game"></a><br>Platform game</td>
  </tr>
</table>

<a name="msx"></a>
<h2>MSX1</h2>

<p>Choose the computer and its BIOS at startup. In Qt, the title bar and machine menu identify the active model. Restart the emulator to change it.</p>

<table>
  <thead><tr><th>Computer</th><th>Startup options</th><th>Installed RAM</th><th>BIOS languages</th></tr></thead>
  <tbody>
    <tr><td>Standard MSX</td><td>Omit <code>/m</code></td><td>16 KiB</td><td>English, PAL only</td></tr>
    <tr><td>Spectravideo SVI-728</td><td><code>/mSVI728 /w0</code></td><td>64 KiB</td><td>English, Spanish</td></tr>
    <tr><td>SVI-728 with SVI-747 cartridge</td><td><code>/mSVI728 /w1</code></td><td>128 KiB</td><td>English, Spanish</td></tr>
    <tr><td>Sony HB-10P</td><td><code>/mSONYHB10P</code></td><td>16 KiB</td><td>English</td></tr>
    <tr><td>Philips VG-8010</td><td><code>/mPHILIPSVG8010</code></td><td>32 KiB</td><td>English, French</td></tr>
    <tr><td>Canon V-20</td><td><code>/mCANONV20</code></td><td>64 KiB</td><td>English</td></tr>
  </tbody>
</table>

<p>The SVI-747 adds 64 KiB in a cartridge slot. The Z80 can address 64 KiB at a time. MSX software switches slots to select which memory is visible in each 16 KiB page. The free space reported by BASIC is only the part available to BASIC programs.</p>

<pre><code>MSXEmulatorQt.exe /mSVI728 /w1 /iESP
MSXEmulatorC.exe /mCANONV20 /w0 /p101</code></pre>

<p>The second command connects the CAS injection device. At the local console, enter <code>LOADPERDATA 101 GAME.CAS</code> with your own filename. For a BASIC tape, click the MSX display and type <code>LOAD "CAS:",R</code>. Other tapes may require a different loader. Use <code>VDP</code> or <code>PSG</code> at the console to inspect video or sound.</p>

<table>
  <thead><tr><th>PC keyboard</th><th>On the emulated computer</th></tr></thead>
  <tbody>
    <tr><td><kbd>Left Ctrl / Right Ctrl</kbd></td><td>GRAPH / CTRL</td></tr>
    <tr><td><kbd>Left Alt or F6</kbd></td><td>CODE</td></tr>
    <tr><td><kbd>End / Page Up</kbd></td><td>STOP / SELECT</td></tr>
    <tr><td><kbd>F1 to F5</kbd></td><td>MSX function keys F1 to F5</td></tr>
    <tr><td><kbd>Right Ctrl + End</kbd></td><td>CTRL + STOP</td></tr>
  </tbody>
</table>

<table>
  <tr>
    <td align="center"><a href="docs/MSXData/Qt-svi728.png"><img src="docs/MSXData/Qt-svi728.png" width="285" alt="SVI-728 in Qt"></a><br>SVI-728 in Qt</td>
    <td align="center"><a href="docs/MSXData/Qt-canon-v20.png"><img src="docs/MSXData/Qt-canon-v20.png" width="285" alt="Canon V-20 in Qt"></a><br>Canon V-20 in Qt</td>
    <td align="center"><a href="docs/MSXData/Qt-grid.png"><img src="docs/MSXData/Qt-grid.png" width="285" alt="SVI-728 diagnostic grid"></a><br>SVI-728 diagnostic grid</td>
  </tr>
</table>

<a name="development"></a>
<h2>Development</h2>

<p>To build on Windows, start with <a href="Configure.docx">Configure.docx</a>. It covers Visual Studio 2022, the C++20 toolchain, the Windows SDK, RakNet, SDL and the optional Qt Widgets projects. Open <a href="Emulators.sln">Emulators.sln</a> with Debug and x86 for the first build. The shared build settings default to SDL3. Keep the same SDL backend and architecture across projects, libraries and runtime files.</p>

<p>To explore the implementation, start with the <a href="src/CORE">CPU, memory and device abstractions</a>. Compare the <a href="src/F6500">6500 family</a> and <a href="src/FZ80">Z80</a> implementations, then follow a machine such as the <a href="src/MSX">MSX</a> from its memory map to its input devices. The <a href="src/ASSEMBLER">assembler</a>, <a href="src/CONSOLE">command consoles</a> and <a href="src/QTCONSOLE">Qt interface</a> provide tools for loading programs and inspecting execution.</p>

<h3>Technical references and acknowledgements</h3>

<p>The C64 video implementation draws on Christian Bauer’s description of the VIC-II, available as <code>VIC-Article.gz</code> in the <a href="https://www.zimmers.net/anonftp/pub/cbm/documents/chipdata/index.html">Zimmers chip documentation archive</a>. The alternative SID implementation uses the <a href="https://www.zimmers.net/anonftp/pub/cbm/crossplatform/emulators/resid/index.html">reSID library</a>.</p>

<h3>License</h3>

<p>Developed by <strong>Ignacio Cea Forniés</strong>. Copyright © 2023. See the <a href="LICENSE.txt">GNU General Public License, version 3</a>.</p>
