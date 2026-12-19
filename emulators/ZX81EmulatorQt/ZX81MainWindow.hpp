/** \ingroup ZX81 */
/*@{*/

/**
 * @file
 * File: ZX81MainWindow.hpp \n
 * Description: Qt main window for the ZX80 and ZX81. \n
 */

#ifndef __ZX81_ZX81MAINWINDOW__
#define __ZX81_ZX81MAINWINDOW__

#include <QtConsole/QtMainWindow.hpp>
#include <ZX81/Type.hpp>

namespace ZX81
{
	class ZX81MainWindow final : public MCHEmul::QtMainWindow
	{
		public:
		ZX81MainWindow ();

		void setMachineType (Type type);

		protected:
		void fillGridColors (QComboBox& colors) const override;
		bool acceptsEmulatedKey (SDL_Scancode key) const override;

		PeripheralConnectionOptions peripheralConnectionOptions (const MCHEmul::Emulator& emulator, int id) const override;
		PeripheralFileOptions peripheralFileOptions (const MCHEmul::IOPeripheral& peripheral) const override;
		void peripheralFileLoaded (MCHEmul::Emulator& emulator, int id) override;
		std::vector <PrinterInfo> connectedPrinters () const override;

		private:
		//-----
		void showULAStatus ()
							{ showCommandResult (tr ("ULA Status"), "ULA"); }
		void toggleULAEvents (bool enabled);
		void updateULAEventsAction ();
		void showDisplayFile ()
							{ showCommandResult (tr ("Display File"), "DFDUMP"); }
		void showCharacterPatterns ()
							{ showIndexedCommandResult (tr ("Character Patterns"), "CHARSDRAW", 0, 63); }
		void showSystemVariables ()
							{ showCommandResult (tr ("System Variables"), "SYSVARS"); }
		void showSystemVariable ();
		//-----

		private:
		QMenu* _machineMenu;
		QAction* _ulaEventsAction;
	};
}

#endif

// End of the file
/*@}*/
