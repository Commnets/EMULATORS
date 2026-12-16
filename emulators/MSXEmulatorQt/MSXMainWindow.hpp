/** \ingroup MSX */
/*@{*/

/**
 *	@file
 *	File: MSXMainWindow.hpp \n
 *	Framework: CPU Emulators library \n
 *	Description: Qt main window for the MSX emulator. \n
 *	Versions: 1.0 Initial
 */

#ifndef __MSX_MSXMAINWINDOW__
#define __MSX_MSXMAINWINDOW__

#include <QtConsole/QtMainWindow.hpp>

namespace MSX
{
	class MSXMainWindow final : public MCHEmul::QtMainWindow
	{
		public:
		MSXMainWindow ();

		void setMachineName (const std::string& name);

		protected:
		bool acceptsEmulatedKey (SDL_Scancode key) const override;

		unsigned int joystickPortCount () const override
							{ return (2); }
		void joystickAssignmentChanged
			(MCHEmul::Emulator& emulator, int oldId, int newId) override;

		PeripheralFileOptions peripheralFileOptions
			(const MCHEmul::IOPeripheral& peripheral) const override;
		void peripheralFileLoaded (MCHEmul::Emulator& emulator, int id) override;

		void fillGridColors (QComboBox& colors) const override;

		private:
		//-----
		void showVDPStatus ()
							{ showCommandResult (tr ("VDP Status"), "VDP"); }
		void showPSGStatus ()
							{ showCommandResult (tr ("PSG Status"), "PSG"); }
		void showPatternNameTable ()
							{ showCommandResult (tr ("Pattern Name Table"), "PNAME"); }
		void showPatternGenerationTable ()
							{ showCommandResult (tr ("Pattern Generation Table"), "PGEN"); }
		void showColorNameTable ()
							{ showCommandResult (tr ("Color Name Table"), "CNAME"); }
		void showSprites ()
							{ showIndexedCommandResult (tr ("Sprites"), "SPRITESDRAW", 1, 32); }
		void showVDPMemory ()
							{ vdpMemory (false); }
		void setVDPMemory ()
							{ vdpMemory (true); }
		void vdpMemory (bool write);
		void toggleVDPEvents (bool enabled);
		void updateVDPEventsAction ();
		//-----

		private:
		QMenu* _machineMenu;
		QAction* _vdpEventsAction;
	};
}

#endif

// End of the file
/*@}*/
