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
	class C64MainWindow final : public MCHEmul::QtMainWindow
	{
		public:
		C64MainWindow ();

		protected:
		virtual bool acceptsEmulatedKey (SDL_Scancode key) const override;
		virtual bool acceptsEmulatedMouse () const override
							{ return (true); }

		private:
		/** Device settings reserved for implementation. */
		void configurePaddles () { }
		void configureLightPen () { }
		void selectSIDBackend () { }

		//-----
		/** C64 inspectors reserved for implementation. */
		void showVICIIStatus () { }
		void showVICIIEvents () { }
		void showCIA1Status () { }
		void showCIA2Status () { }
		void showPLAStatus () { }
		void showSIDStatus () { }
		void showScreenMemory () { }
		void showColorMemory () { }
		void showBitmapMemory () { }
		void showSpritesMemory () { }
		void showSprites () { }
		void showCharacters () { }
		void configureRasterInterruptPositions () { }
		//-----
	};
}

#endif

// End of the file
/*@}*/
