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

		private:
		/** Device settings reserved for implementation. */
		void configurePaddles () { }
		void configureLightPen () { }
		void selectSIDBackend () { }

		//-----
		/** C64 diagnostics use the console commands and the shared result viewer. */
		void showVICIIStatus ();
		void showVICIIEvents () { }
		void showCIA1Status ();
		void showCIA2Status ();
		void showPLAStatus ();
		void showSIDStatus ();
		void showScreenMemory ();
		void showColorMemory ();
		void showBitmapMemory ();
		void showSpritesMemory ();
		void showSprites ();
		void showCharacters ();
		void configureRasterInterruptPositions () { }
		//-----
	};
}

#endif

// End of the file
/*@}*/
