# Qt readiness and verification

Plan this boundary during architecture. Apply $emulators-qt-console-builder for the implementation, user guide and deployment details. Start from C64EmulatorQt and compare the closest model and media behavior in MSX, ZX81 or ZXSpectrum.

- Expose an optional borrowed screen window while preserving standalone creation. Obtain geometry, pixel aspect, active model and peripheral capabilities from the initialized emulator. Keep Qt event processing separate from emulated clocks.
- Check QApplication and SDL initialization order, window lifetime, failed initialization without an active timer, emulator detachment and shutdown. Test the applicable SDL branches.
- Map actions to available services. Re-read state after commands and when opening menus. Preserve shortcuts, release held input on focus loss and verify joystick routing, mouse coordinates, resizing, DPI and aspect ratio.
- Exercise default and alternate models, title and menu identity, startup /h, User Guide and Command Reference. Check compatible media, manually entered incompatible paths, preservation of mounted media on failure and writable Save As formats.
- Verify embedded and application icons, canonical guide, qt.conf and platforms/qwindows.dll from the actual deployment and installation directories. For shared QtConsole changes identify and regress affected families.
