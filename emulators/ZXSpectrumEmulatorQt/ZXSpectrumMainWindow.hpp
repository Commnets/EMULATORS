/** \ingroup ZXSPECTRUM */
/*@{*/

/**
	@file
	File: ZXSpectrumMainWindow.hpp \n
	Framework: CPU Emulators library \n
	Description: Qt window hosting the ZX Spectrum emulator.
*/

#ifndef __ZXSPECTRUM_MAINWINDOW__
#define __ZXSPECTRUM_MAINWINDOW__

#include <QTCONSOLE/QtMainWindow.hpp>

namespace ZXSPECTRUM
{
	class ZXSpectrumMainWindow final : public MCHEmul::QtMainWindow
	{
		public:
		ZXSpectrumMainWindow ();

		protected:
		virtual bool acceptsEmulatedKey (SDL_Scancode key) const override;
		virtual PeripheralConnectionOptions peripheralConnectionOptions
			(const MCHEmul::Emulator& emulator, int id) const override;
		virtual PeripheralFileOptions peripheralFileOptions
			(const MCHEmul::IOPeripheral& peripheral) const override;
		virtual void peripheralFileLoaded (MCHEmul::Emulator& emulator, int id) override;
		virtual std::vector <PrinterInfo> connectedPrinters () const override;
		virtual void fillGridColors (QComboBox& colors) const override;

		private:
		//-----
		void showULAStatus ()
							{ showCommandResult (tr ("ULA Status"), "ULA"); }
		void toggleULAEvents (bool enabled);
		void updateULAEventsAction ();
		void showScreenMemory ()
							{ showCommandResult (tr ("Screen Memory"), "SCREENDUMP"); }
		void showColourAttributes ()
							{ showCommandResult (tr ("Colour Attributes"), "COLORDUMP"); }
		void showCharacterPatterns ();
		void showSystemVariables ()
							{ showCommandResult (tr ("System Variables"), "SYSVARS"); }
		void showSystemVariable ();
		//-----

		private:
		QAction* _ulaEventsAction; // Owned by the ZX Spectrum menu.
	};
}

#endif

// End of the file
/*@}*/
