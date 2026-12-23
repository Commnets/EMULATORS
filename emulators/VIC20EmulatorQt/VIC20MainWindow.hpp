#ifndef __VIC20_VIC20MAINWINDOW__
#define __VIC20_VIC20MAINWINDOW__

#include <QTCONSOLE/QtMainWindow.hpp>
#include <QtCore/QElapsedTimer>
#include <map>

namespace VIC20
{
	/** VIC20 menu, input, peripheral and display settings for QtConsole. */
	class VIC20MainWindow final : public MCHEmul::QtMainWindow
	{
		public:
		VIC20MainWindow ();

		protected:
		virtual bool eventFilter (QObject* object, QEvent* event) override;
		virtual bool acceptsEmulatedKey (SDL_Scancode key) const override;
		virtual bool acceptsEmulatedMouse () const override
							{ return (true); }
		virtual unsigned int joystickPortCount () const override
							{ return (1); }
		virtual void joystickAssignmentChanged
			(MCHEmul::Emulator& emulator, int oldId, int newId) override;

		virtual PeripheralConnectionOptions peripheralConnectionOptions
			(const MCHEmul::Emulator& emulator, int id) const override;
		virtual PeripheralFileOptions peripheralFileOptions
			(const MCHEmul::IOPeripheral& peripheral) const override;
		virtual std::vector <PrinterInfo> connectedPrinters () const override;

		virtual void fillGridColors (QComboBox& colors) const override;

		private:
		void showVICIStatus ()
							{ showCommandResult (tr ("VIC-I"), "VICI"); }
		void showVIA1Status ()
							{ showCommandResult (tr ("VIA 1"), "VIA1"); }
		void showVIA2Status ()
							{ showCommandResult (tr ("VIA 2"), "VIA2"); }
		void showScreenMemory ()
							{ showCommandResult (tr ("Screen Memory"), "SCREENDUMP"); }
		void showColorMemory ()
							{ showCommandResult (tr ("Color Memory"), "COLORDUMP"); }
		void showCharacters ()
							{ showCommandResult (tr ("Draw Characters"), "CHARSDRAW"); }

		void toggleLightPen (bool enabled);
		void updateMachineMenu ();
		void changeExpansion (QAction* action);

		private:
		std::map <quint32, QElapsedTimer> _keyPressTimes;
		QAction* _lightPenAction;
		QMenu* _expansionMenu;
	};
}

#endif
