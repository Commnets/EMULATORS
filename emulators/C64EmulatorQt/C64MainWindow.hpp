/** \ingroup C64 */
/*@{*/

/**
 *	@file
 *	File: C64MainWindow.hpp \n
 *	Framework: CPU Emulators library \n
 *	Author: Ignacio Cea Fornies (EMULATORS library) \n
 *	Creation Date: 01/12/2026 \n
 *	Description: Qt window hosting the C64 screen.
 *	Versions: 1.0 Initial
 */

#ifndef __C64_C64MAINWINDOW__
#define __C64_C64MAINWINDOW__

#include <QTCONSOLE/QtMainWindow.hpp>

namespace C64
{
	/** Supplies the C64 input rules, peripheral constraints and extra menu to QtConsole. \n
		The shared window owns the host input path and result viewer. C64 and Commodore
		commands obtain machine state from the emulator. */
	class C64MainWindow final : public MCHEmul::QtMainWindow
	{
		public:
		C64MainWindow ();

		protected:
		/** Keeps the C64 keyboard map and RESTORE in the emulated input path. */
		virtual bool acceptsEmulatedKey (SDL_Scancode key) const override;
		/** Allows the host mouse to supply the emulated light pen. */
		virtual bool acceptsEmulatedMouse () const override
							{ return (true); }

		/** Supplies datasette exclusivity and IEC addresses to the shared selector. */
		virtual PeripheralConnectionOptions peripheralConnectionOptions
			(const MCHEmul::Emulator& emulator, int id) const override;
		virtual PeripheralFileOptions peripheralFileOptions
			(const MCHEmul::IOPeripheral& peripheral) const override;

		virtual std::vector <PrinterInfo> connectedPrinters () const override;

		virtual void fillGridColors (QComboBox& colors) const override;
		virtual QCheckBox* addGridOption (QFormLayout& form) const override;

		private:
		/** C64-specific input settings. */
		void togglePaddle (unsigned char port, bool enabled);
		void toggleLightPen (bool enabled);
		void updateControllerActions ();

		//-----
		/** C64 diagnostics use the console commands and the shared result viewer. */
		void showVICIIStatus ()
							{ showCommandResult (tr ("VIC-II"), "VICII"); }
		void toggleVICIIEvents (bool enabled);
		void updateVICIIEventsAction ();
		void showCIA1Status ()
							{ showCommandResult (tr ("CIA 1"), "CIA1"); }
		void showCIA2Status ()
							{ showCommandResult (tr ("CIA 2"), "CIA2"); }
		void showPLAStatus ()
							{ showCommandResult (tr ("PLA"), "PLA"); }
		void showSIDStatus ()
							{ showCommandResult (tr ("SID"), "SID"); }
		/** Video queries let the VIC-II commands select the corresponding memory view. */
		void showScreenMemory ()
							{ showCommandResult (tr ("Screen Memory"), "SCREENDUMP"); }
		void showColorMemory ()
							{ showCommandResult (tr ("Color Memory"), "COLORDUMP"); }
		void showBitmapMemory ()
							{ showCommandResult (tr ("Bitmap Memory"), "BITMAPDUMP"); }
		void showSpritesMemory ()
							{ showCommandResult (tr ("Sprite Memory"), "SPRITESDUMP"); }
		void showSprites ()
							{ showCommandResult (tr ("Draw Sprites"), "SPRITESDRAW"); }
		void showCharacters ()
							{ showCommandResult (tr ("Draw Characters"), "CHARSDRAW"); }
		//-----

		private:
		QAction* _vicIIEventsAction; // Owned by the C64 menu.
		QAction* _paddleActions [2]; // Owned by the Paddles submenu.
		QAction* _lightPenAction; // Owned by the C64 menu.
	};
}

#endif

// End of the file
/*@}*/
