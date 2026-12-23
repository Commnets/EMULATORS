/** \ingroup QTCONSOLE */
/*@{*/

/**
 *	@file
 *	File: QtMainWindow.hpp \n
 *	Framework: CPU Emulators library \n
 *	Author: Ignacio Cea Fornies (EMULATORS library) \n
 *	Creation Date: 05/12/2026 \n
 *	Description: Shared Qt window hosting the SDL screen of an emulator.
 *	Versions: 1.0 Initial
 */

#ifndef __MCHEMUL_QTMAINWINDOW__
#define __MCHEMUL_QTMAINWINDOW__

#include <CORE/SDL.hpp>
#include <CORE/CmdExecuter.hpp>
#include <CORE/IOPeripheral.hpp>
#include <QAction>
#include <QtCore/QAbstractNativeEventFilter>
#include <QtCore/QPointer>
#include <QtCore/QStringList>
#include <QtWidgets/QMainWindow>
#include <QtWidgets/QMenu>
#include <QtWidgets/QDialog>
#include <QtWidgets/QPlainTextEdit>
#include <QtWidgets/QTreeWidgetItem>
#include <EMULATORS/Emulator.hpp>
#include <map>
#include <set>
#include <string>
#include <typeindex>
#include <vector>

class QCheckBox;
class QComboBox;
class QFormLayout;
class QKeyEvent;
class QLabel;
class QLineEdit;
class QListWidget;
class QMouseEvent;
class QPushButton;
class QSpinBox;
class QTimer;
class QTreeWidget;

namespace MCHEmul
{
	class CommandBuilder;
	class Computer;
	class DatasettePeripheral;
	class Typewriter;
	class Screen;

	/** Provides the main window for an emulator hosted by Qt. \n
		Qt owns the native panel and the event loop. The borrowed Emulator runs CPU and I/O
		cycles on the Qt thread, and its Screen presents through SDL in that panel. \n
		Derived windows supply the machine-specific command builder, input decisions and
		peripheral rules. Menu handlers, dialogs and emulation slices share the same thread. */
	class QtMainWindow : public QMainWindow,
		public QAbstractNativeEventFilter
	{
		public:
		/** The result window takes ownership of the supplied command builder so repeated
			queries use the same command chain and formatters as the corresponding console. \n
			The optional guide name is resolved beside the executable or in its working directory. */
		QtMainWindow (const QString& title, CommandBuilder* commandBuilder,
			const QString& userGuideFileName = QString ());

		/** Realizes the panel and returns the native handle used to construct the emulator's Screen. \n
			SDL borrows the handle, so the panel must outlive the Screen. */
		void* screenWindow ()
							{ return (reinterpret_cast <void*> (_screenPanel -> winId ())); }
		/** Shows the startup options of the supplied emulator in a modal dialog. \n
			The emulator does not need to be initialized or attached to the window. */
		void showStartupHelp (const Emulator& emulator);
		/** Borrows an initialized emulator. Passing nullptr stops the timer and detaches
			the dialogs and SDL input filter before the caller destroys the emulator. */
		void setEmulator (Emulator* emulator);
		/** Schedules the initial panel fit and starts the slice timer after the window is shown. */
		void startEmulation ();

		protected:
		/** Routes input addressed to the SDL host panel. Events outside the panel
			follow normal Qt dispatch so menus and dialogs retain their own input. */
		virtual bool eventFilter (QObject* object, QEvent* evnt) override;
		/** Intercepts Windows dead keys before Qt translates them. */
#if QT_VERSION >= QT_VERSION_CHECK (6, 0, 0)
		virtual bool nativeEventFilter
			(const QByteArray& eventType, void* message, qintptr* result) override;
#else
		virtual bool nativeEventFilter
			(const QByteArray& eventType, void* message, long* result) override;
#endif
		/** Machine-specific gates for forwarding physical keys and pointer events to SDL. */
		virtual bool acceptsEmulatedKey (SDL_Scancode key) const = 0;
		virtual bool acceptsEmulatedMouse () const
							{ return (false); }

		/** Zero keeps the unrestricted joystick assignment interface. */
		virtual unsigned int joystickPortCount () const
							{ return (0); }
		/** Called after the dialog changes the destination of a joystick. */
		virtual void joystickAssignmentChanged (Emulator&, int, int) { }

		const Computer* computer () const
							{ return ((_emulator == nullptr) ? nullptr : _emulator -> computer ()); }

		/** Extension points for machine-specific actions that belong under Devices. */
		QMenu& inputMenu ()
							{ return (*_inputMenu); }
		QMenu& audioMenu ()
							{ return (*_audioMenu); }

		/** Inserts the machine menu before Help. */
		QMenu* addMachineMenu (const QString& title);
		/** Connects an action whose implementation is still pending and leaves it disabled. */
		template <typename Window>
		inline void addPendingAction (QMenu& menu, const QString& text, Window* window,
			void (Window::*handler) ());
		/** Registers a query whose availability follows the lifetime of the attached emulator. */
		template <typename Window>
		inline void addQueryAction (QMenu& menu, const QString& text, Window* window,
			void (Window::*handler) ());

		/** Runs a read-only command through the emulator's command builder and shows the result
			as a snapshot in the common inspector. Refresh repeats that command on demand. */
		void showCommandResult (const QString& title, const std::string& command)
							{ _resultWindow -> showQuery (title, command); }

		/** Shows a query that takes an inclusive list of integer indices. */
		void showIndexedCommandResult (const QString& title, const std::string& command, int minimum, int maximum)
							{ _resultWindow -> showIndexedQuery (title, command, minimum, maximum); }

		/** Shows a query that takes one argument from a list of choices. */
		void showChoiceCommandResult (const QString& title, const std::string& command,
			const QStringList& choices)
							{ _resultWindow -> showChoiceQuery (title, command, choices); }

		/** Runs a machine command without opening the result window. */
		bool executeMachineCommand (const std::string& command)
							{ return (_resultWindow -> executeAction (command)); }

		/** Machine-specific policy for one entry in the peripheral catalog. \n
			A resource identifies an exclusive port or address. Replacement on check is useful
			for alternative devices on one port. Attributes are passed to the peripheral builder. */
		struct PeripheralConnectionOptions
		{
			QString _detail;
			QString _resource;
			bool _replaceOnCheck = false;
			Attributes _attributes;
			bool _available = true;
		};

		/** Resolves the resource and configuration for this ID before the selector applies
			any changes. Implementations should inspect existing instances without creating one. */
		virtual PeripheralConnectionOptions
			peripheralConnectionOptions (const Emulator&, int) const
							{ return (PeripheralConnectionOptions { }); }

		struct PeripheralFileFormat
		{
			QString _pattern;
			std::type_index _type;
		};

		struct PeripheralFileOptions
		{
			QString _label;
			std::vector <PeripheralFileFormat> _loadFormats;
			std::vector <PeripheralFileFormat> _saveFormats;
		};

		/** Describes the formats a connected peripheral can load and save. */
		virtual PeripheralFileOptions peripheralFileOptions (const IOPeripheral&) const
							{ return (PeripheralFileOptions { }); }
		/** Runs after the peripheral accepts a file in the common Load dialog. */
		virtual void peripheralFileLoaded (Emulator&, int) { }

		struct PrinterInfo
		{
			int _id;
			int _deviceNumber; // Negative for printers without an IEC address.
			QString _description;
			QString _fileName;
			bool _canFinishPage;
		};

		virtual std::vector <PrinterInfo> connectedPrinters () const
							{ return (std::vector <PrinterInfo> ()); }

		/** File menu handlers. */
		virtual void connectPeripheral ();
		virtual void loadFile ();
		virtual void saveFileAs ();
		virtual void exitApplication ()
							{ close (); }

		/** Control menu handlers. */
		virtual void runEmulation ();
		virtual void stopEmulation ();
		virtual void stepInstruction ();
		virtual void stepUntilStack ();
		virtual void softReset ()
							{ requestReset (0); }
		virtual void hardReset ()
							{ requestReset (2); }
		virtual void showSpeedSettings ();

		/** Device management handlers. */
		virtual void showConnectedDevices ()
							{ showCommandResult (tr ("Connected Devices"), "PERIPHERALS"); }
		virtual void showDatasette ();
		void showTypewriter ();
		virtual void showPrinters ();
		virtual void assignJoystick ();
		virtual void toggleSound ();

		/** Display and capture handlers. */
		virtual void toggleCRTEffect ();
		void configureGrid ();
		virtual void saveScreenshot ();

		/** Supplies the grid color indices supported by the machine. */
		virtual void fillGridColors (QComboBox& colors) const;
		/** A checked option supplies the second positional parameter to GRIDON. */
		virtual QCheckBox* addGridOption (QFormLayout&) const
							{ return (nullptr); }

		virtual std::string gridOptionArgument () const
							{ return ("1"); }

		/** Debug tool handlers. */
		virtual void showCPUInspector ()
							{ showCommandResult (tr ("CPU"), "CPUSTATUS"); }
		virtual void editCPURegister ();
		virtual void setProgramCounter ();
		virtual void showMemoryInspector ()
							{ _resultWindow -> showMemory (); }
		virtual void showMemoryStructure ()
							{ showCommandResult (tr ("Memory Structure"), "MEMORYSTR"); }
		virtual void decompileMemory ()
							{ _resultWindow -> showDecompile (); }
		virtual void analyzeMemory ()
							{ showCommandResult (tr ("Memory Analysis"), "MEMORYANALYSIS"); }
		virtual void showBreakpoints ();
		virtual void showChipInspector ()
							{ showCommandResult (tr ("Chips"), "CHIPS"); }
		virtual void showInterrupts ()
							{ showCommandResult (tr ("Interrupts"), "INTERRUPTS"); }
		virtual void showHooks ();

		/** Help menu handlers. */
		virtual void openUserGuide ();
		virtual void showCommandReference ()
							{ showCommandResult (tr ("Command Reference"), "HELP"); }
		virtual void showAbout ();

		private:
		/** Adapts the console command executor to one reusable, non-modal result window. \n
			It formats a snapshot using the command's own formatter and keeps the command text
			for Refresh. It borrows the current Computer only while the emulator is attached. */
		class ResultWindow final : public QDialog, private CommandExecuter
		{
			public:
			ResultWindow (CommandBuilder* commandBuilder, QtMainWindow& window);

			void setComputer (Computer* computer);
			void showQuery (const QString& title, const std::string& command);
			void showIndexedQuery (const QString& title, const std::string& command, int minimum, int maximum);
			void showChoiceQuery (const QString& title, const std::string& command,
				const QStringList& choices);
			void showDecompile ()
							{ showRange (RangeMode::_DECOMPILE); }
			void showMemory ()
							{ showRange (RangeMode::_MEMORY); }
			bool executeAction (const std::string& commandText);
			bool executeAction (const std::string& commandName, const Attributes& parameters, InfoStructure& result);

			private:
			enum class RangeMode { _NONE, _DECOMPILE, _MEMORY, _INDICES, _CHOICE };

			void showRange (RangeMode mode);
			void presentResult (const QString& title);
			void refresh ();
			void refreshRange ();
			void updateIndexRangeValidation ();
			void displayMemory (unsigned int start, unsigned int end, int width);
			void showRangeError (const QString& message);
			virtual void manageAnswer (Command* command, const InfoStructure& result) override;
			virtual void manageErrorInExecution
				(Command* command, const InfoStructure&) override
							{ _output -> setPlainText (tr ("Could not execute %1.").arg (QString::fromStdString (command -> name ()))); }

			private:
			QtMainWindow& _window;
			QPlainTextEdit* _output;
			QWidget* _rangePanel;
			QLineEdit* _rangeAddress;
			QLineEdit* _rangeCount;
			QLineEdit* _rangeEnd;
			QComboBox* _rangeLimit;
			QLabel* _rangeCountLabel;
			QLabel* _rangeError;
			QPushButton* _rangeButton;
			QWidget* _indexRangePanel;
			QSpinBox* _firstIndex;
			QSpinBox* _lastIndex;
			QLabel* _indexRangeError;
			QLabel* _displayedIndices;
			QComboBox* _queryChoice;
			QPushButton* _refreshButton;

			// Implementation
			Computer* _computer;
			std::string _command;
			RangeMode _rangeMode;
		};

		/** Edits the active breakpoints through the shared console commands. */
		class BreakpointsWindow final : public QDialog
		{
			public:
			explicit BreakpointsWindow (QtMainWindow& window);

			void refresh (const QString& selection = QString ());

			private:
			void addBreakpoint ();
			void removeBreakpoint ();
			bool changeBreakpoint (const std::string& command, const QString& address,
				const std::string& successMessage);

			private:
			QtMainWindow& _window;
			QListWidget* _breakpoints;
			QLineEdit* _address;
			QPushButton* _remove;
			QLabel* _status;
		};

		/** Lists and edits the hooks installed in the current computer. */
		class HooksWindow final : public QDialog
		{
			public:
			explicit HooksWindow (QtMainWindow& window);

			bool refresh (const QString& selection = QString ());

			private:
			void suggestId ();
			void addHook ();
			void removeHook ();

			private:
			QtMainWindow& _window;
			QTreeWidget* _hooks;
			QSpinBox* _id;
			QLineEdit* _start;
			QLineEdit* _end;
			QPushButton* _remove;
			QLabel* _status;
		};

		/** Edits the desired peripheral selection separately from the live computer. \n
			The catalog determines which IDs the user can change. Acceptance applies the
			difference against the initial checkboxes to the current connections. */
		class PeripheralSelector final : public QDialog
		{
			public:
			PeripheralSelector (QtMainWindow& window, Emulator& emulator);

			private:
			/** Validates the requested changes and reports partial failures in the selector. */
			virtual void accept () override;

			/** Keeps the catalog ID separate from the display text, which may be shared by several rows. */
			void addPeripheral (const IOPeripheral::Info& peripheral);
			/** Updates checkboxes for mutually exclusive variants before they reach the core. */
			void peripheralChanged (QTreeWidgetItem* item, int column);

			QString peripheralName (int id) const
							{ return (tr ("%1 (ID %2)").arg (_rows.at (id) -> text (0)).arg (id)); }
			std::set <int> selectedIds () const;
			/** Reports live connections limited to the IDs in the catalog. */
			std::set <int> connectedIds () const;
			QString validateSelection (const std::set <int>& target) const;

			/** Resets the checkbox baseline to the actual connections after a partial application. */
			void reloadFromComputer ();

			private:
			QtMainWindow& _window;
			Emulator& _emulator;
			QTreeWidget* _peripherals;
			QLabel* _status;

			// Implementation
			std::map <int, QTreeWidgetItem*> _rows;
			std::set <int> _initialSelection;
		};

		/** Selects a connected peripheral and the file to load or save. */
		class PeripheralFileDialog final : public QDialog
		{
			public:
			enum class Mode { _LOAD, _SAVE_AS };

			PeripheralFileDialog (QtMainWindow& window, Emulator& emulator, Mode mode);

			private:
			virtual void accept () override;
			const IOPeripheral* selectedPeripheral () const;
			void browse ();
			void browseSaveFile (const IOPeripheral& peripheral);
			void saveSelectedFile (const IOPeripheral& peripheral);
			void updateSelection ();

			private:
			QtMainWindow& _window;
			Emulator& _emulator;
			const Mode _mode;
			QComboBox* _peripherals;
			QLineEdit* _file;
			QPushButton* _browse;
			QPushButton* _apply;
			QLabel* _status;
		};

		/** Keeps the tape controls available while the computer is waiting for input. */
		class DatasetteWindow final : public QDialog
		{
			public:
			explicit DatasetteWindow (QtMainWindow& window);

			private:
			DatasettePeripheral* connectedDatasette () const;
			std::map <QString, int> transportCommands (const DatasettePeripheral& datasette) const;
			void updateStatus ();
			void pressButton (const QString& name);

			private:
			QtMainWindow& _window;
			QLabel* _media;
			QLabel* _position;
			QLabel* _motor;
			QLabel* _status;
			std::map <QString, QPushButton*> _buttons;
		};

		/** Controls the output of one connected printer without borrowing the peripheral. */
		class TypewriterWindow final : public QDialog
		{
			public:
			explicit TypewriterWindow (QtMainWindow& window);

			private:
			Typewriter* connectedTypewriter () const;
			void updateStatus ();
			void pressButton (int command, QPushButton& button);

			private:
			QtMainWindow& _window;
			QLabel* _status;
			QLabel* _position;
			QPushButton* _play;
			QPushButton* _stop;
			QPushButton* _beginning;
		};

		class PrintersWindow final : public QDialog
		{
			public:
			explicit PrintersWindow (QtMainWindow& window);

			void refresh ();

			private:
			bool selectedPrinter (PrinterInfo& printer) const;
			void updateSelection ();
			void openOutputFolder ();
			void finishPage ();

			private:
			QtMainWindow& _window;
			QComboBox* _printers;
			QLabel* _fileName;
			QPushButton* _openFolder;
			QPushButton* _finishPage;
			QLabel* _status;
		};

		/** Displays the detected joysticks and edits one assignment at a time. */
		class JoystickAssignmentWindow final : public QDialog
		{
			public:
			explicit JoystickAssignmentWindow (QtMainWindow& window);

			bool refresh ();

			private:
			QString destinationText (int source, int destination) const;
			void selectDestination (int source, int destination);
			void applyAssignment ();

			private:
			QtMainWindow& _window;
			QTreeWidget* _joysticks;
			QSpinBox* _source;
			QSpinBox* _destination;
			QLabel* _status;
		};

		void requestReset (unsigned int level);
		void setSpeedPercent (int percent, bool custom);
		void updateSpeedMenu ();
		void createMenus ();
		void createDebugActions (QMenu& menu);
		void updateDebugActions ();
		void configureDebug (bool interrupts);
		bool runDebugCommand (const std::string& name, const Attributes& parameters = { });
		const CPU* stoppedCPU () const;
		QString hexadecimalDigits (const QString& text) const;

		/** Chooses the initial panel size using the monitor work area and device pixel ratio. */
		void sizeForScreen (const Screen& screen);
		/** Runs a bounded batch through Emulator::runCycle and handles restart requests. */
		void runEmulationSlice ();
		void updateControlActions ();
		void updateDeviceActions ();
		QString savePattern (const IOPeripheral& peripheral) const;
		void updateSaveAsAction ();
		void updateGridAction ();
		void updatePerformanceStatus ();

		bool routeKey (const QKeyEvent& evnt);
		bool routeMouse (const QMouseEvent& evnt);
		bool mouseWindowPosition (const QMouseEvent& evnt, float& x, float& y) const;
		bool pushKey (SDL_Scancode key, bool pressed) const;
		bool pushMouse (bool movement, bool pressed, float x, float y) const;
		void releasePanelInput ();

		static SDL_Scancode windowsScancode (unsigned int scancode);
		static bool pushSDLEvent (SDL_Event& evnt);
#if MCHEMUL_SDL_VERSION == 2
		static int SDLCALL filterNativeInput (void*, SDL_Event* evnt);
#elif MCHEMUL_SDL_VERSION == 3
		static bool SDLCALL filterNativeInput (void*, SDL_Event* evnt);
#endif

		private:
		const QString _userGuideFileName;
		QWidget* _screenPanel; // Owned by QMainWindow.
		QLabel* _performanceLabel; // Owned by the status bar.
		QAction* _connectAction; // Owned by the File menu.
		QAction* _loadAction;
		QAction* _saveAsAction;
		QAction* _datasetteAction;
		QAction* _assignJoystickAction;
		QAction* _runAction; // Owned by the Control menu.
		QAction* _stopAction;
		QAction* _stepInstructionAction;
		QAction* _stepUntilStackAction;
		QAction* _softResetAction;
		QAction* _hardResetAction;
		QMenu* _speedMenu; // Owned by the Control menu.
		QAction* _otherSpeedAction;
		QAction* _soundAction; // Owned by the Audio menu.
		QAction* _crtEffectAction; // Owned by the View menu.
		QAction* _gridAction;
		QAction* _saveScreenshotAction;
		QAction* _debugOnAction;
		QAction* _debugOffAction;
		QAction* _debugIntOnAction;
		QAction* _debugIntOffAction;
		std::vector <QAction*> _queryActions; // Owned by their menus.
		QMenu* _inputMenu; // Owned by the Devices menu.
		QMenu* _audioMenu;
		QMenu* _helpMenu; // Owned by the menu bar.

		ResultWindow* _resultWindow; // Owned by the window.
		QTimer* _emulationTimer; // Owned by the window.

		Emulator* _emulator;
		const Screen* _inputScreen;

		// Implementation
		QPointer <PeripheralSelector> _peripheralSelector;
		QPointer <PeripheralFileDialog> _fileDialog;
		QPointer <DatasetteWindow> _datasetteWindow;
		QPointer <TypewriterWindow> _typewriterWindow;
		QPointer <BreakpointsWindow> _breakpointsWindow;
		QPointer <HooksWindow> _hooksWindow;
		QPointer <PrintersWindow> _printersWindow;
		QPointer <JoystickAssignmentWindow> _joystickAssignmentWindow;
		std::set <SDL_Scancode> _pressedKeys;
		// Dead keys intercepted before Qt receives their physical press.
		std::set <SDL_Scancode> _nativeDeadKeys;
		bool _leftButtonPressed;
		unsigned int _preferredGridColor;
		int _customSpeedPercent; // Zero when a preset is selected.
		static thread_local bool _pushingPanelInput; // Marks events forwarded through the native SDL filter.
	};

	// ---
	template <typename Window>
	inline void QtMainWindow::addPendingAction
		(QMenu& menu, const QString& text, Window* window, void (Window::*handler) ())
	{
		QAction* action = menu.addAction (text);
		connect (action, &QAction::triggered, window, handler);
		action -> setEnabled (false);
	}

	// ---
	template <typename Window>
	inline void QtMainWindow::addQueryAction
		(QMenu& menu, const QString& text, Window* window, void (Window::*handler) ())
	{
		QAction* action = menu.addAction (text);
		connect (action, &QAction::triggered, window, handler);
		_queryActions.emplace_back (action);
	}
}

#endif

// End of the file
/*@}*/
