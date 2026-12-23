#ifndef __C264_C264MAINWINDOW__
#define __C264_C264MAINWINDOW__

#include <C264/Type.hpp>
#include <QTCONSOLE/QtMainWindow.hpp>

namespace C264
{
	class C264MainWindow final : public MCHEmul::QtMainWindow
	{
		public:
		C264MainWindow ();
		void setMachineType (Type type);

		protected:
		virtual bool acceptsEmulatedKey (SDL_Scancode key) const override;
		virtual unsigned int joystickPortCount () const override
							{ return (2); }
		virtual void joystickAssignmentChanged
			(MCHEmul::Emulator& emulator, int oldId, int newId) override;
		virtual PeripheralConnectionOptions peripheralConnectionOptions
			(const MCHEmul::Emulator& emulator, int id) const override;
		virtual PeripheralFileOptions peripheralFileOptions
			(const MCHEmul::IOPeripheral& peripheral) const override;

		virtual std::vector <PrinterInfo> connectedPrinters () const override;

		virtual void fillGridColors (QComboBox& colors) const override;
		virtual QCheckBox* addGridOption (QFormLayout& form) const override;
		virtual std::string gridOptionArgument () const override
							{ return ("ON"); }

		private:
		void showTEDStatus ()
							{ showCommandResult (tr ("TED"), "TED"); }
		void showScreenMemory ()
							{ showCommandResult (tr ("Screen Memory"), "SCREENDUMP"); }
		void showAttributeMemory ()
							{ showCommandResult (tr ("Attribute Memory"), "ATTRIBUTEDUMP"); }
		void showBitmapMemory ()
							{ showCommandResult (tr ("Bitmap Memory"), "BITMAPDUMP"); }
		void showCharacters ()
							{ showIndexedCommandResult (tr ("Draw Characters"), "CHARSDRAW", 0, 255); }

		void toggleTEDEvents (bool enabled);
		void updateTEDEventsAction ();

		QMenu* _machineMenu;
		QAction* _tedEventsAction;
	};
}

#endif
