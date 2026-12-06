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
#include <QtCore/QPointer>
#include <QtWidgets/QMainWindow>
#include <QtWidgets/QMenu>
#include <QtWidgets/QDialog>
#include <QtWidgets/QPlainTextEdit>
#include <map>
#include <set>
#include <string>
#include <vector>

class QKeyEvent;
class QLabel;
class QMouseEvent;
class QTimer;
class QTreeWidget;
class QTreeWidgetItem;

namespace MCHEmul
{
	class CommandBuilder;
	class Computer;
	class Emulator;
	class Screen;

	/** Provides the main window for an emulator hosted by Qt. \n
		Qt owns the native panel and the event loop. The borrowed Emulator runs CPU and I/O
		cycles on the Qt thread, and its Screen presents through SDL in that panel. \n
		Derived windows supply the machine-specific command builder, input decisions and
		peripheral rules. Menu handlers, dialogs and emulation slices share the same thread. */
	class QtMainWindow : public QMainWindow
	{
		public:
		/** The result window takes ownership of the supplied command builder so repeated
			queries use the same command chain and formatters as the corresponding console. \n
			The optional guide name is resolved beside the executable or in its working directory. */
		QtMainWindow (const QString& title, CommandBuilder* commandBuilder,
			const QString& userGuideFileName = QString ());

		/** Realizes the panel and returns the native handle used to construct the emulator's Screen. \n
			SDL borrows the handle, so the panel must outlive the Screen. */
		void* screenWindow ();
		/** Borrows an initialized emulator. Passing nullptr stops the timer and detaches
			the dialogs and SDL input filter before the caller destroys the emulator. */
		void setEmulator (Emulator* emulator);
		/** Schedules the initial panel fit and starts the slice timer after the window is shown. */
		void startEmulation ();

		protected:
		/** Routes input addressed to the SDL host panel. Events outside the panel
			follow normal Qt dispatch so menus and dialogs retain their own input. */
		virtual bool eventFilter (QObject* object, QEvent* evnt) override;
		/** Machine-specific gates for forwarding physical keys and pointer events to SDL. */
		virtual bool acceptsEmulatedKey (SDL_Scancode key) const = 0;
		virtual bool acceptsEmulatedMouse () const
							{ return (false); }

		const Computer* computer () const;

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
		void showCommandResult (const QString& title, const std::string& command);

		/** Machine-specific policy for one entry in the peripheral catalog. \n
			A resource identifies an exclusive port or address. Replacement on check is useful
			for alternative devices on one port. Attributes are passed to the peripheral builder. */
		struct PeripheralConnectionOptions
		{
			QString _detail;
			QString _resource;
			bool _replaceOnCheck = false;
			Attributes _attributes;
		};

		/** Resolves the resource and configuration for this ID before the selector applies
			any changes. Implementations should inspect existing instances without creating one. */
		virtual PeripheralConnectionOptions 
			peripheralConnectionOptions (const Emulator& emulator, int id) const;

		/** File menu handlers. */
		virtual void connectPeripheral ();
		virtual void loadFile () { }
		virtual void saveFileAs () { }
		virtual void exitApplication ();

		/** Control menu handlers. */
		virtual void runEmulation ();
		virtual void stopEmulation ();
		virtual void stepInstruction ();
		virtual void stepUntilStack ();
		virtual void softReset ();
		virtual void hardReset ();
		virtual void showSpeedSettings () { }

		/** Device management handlers. */
		virtual void showConnectedDevices ();
		virtual void showDiskDrives () { }
		virtual void showDatasette () { }
		virtual void showCartridge () { }
		virtual void showPrinters () { }
		virtual void assignJoystick () { }
		virtual void toggleSound ();

		/** Display and capture handlers. */
		virtual void toggleCRTEffect ();
		virtual void configureGrid () { }
		virtual void saveScreenshot () { }

		/** Debug tool handlers. */
		virtual void showCPUInspector ();
		virtual void editCPURegister () { }
		virtual void setProgramCounter () { }
		virtual void showMemoryInspector ();
		virtual void decompileMemory () { }
		virtual void analyzeMemory () { }
		virtual void showBreakpoints ();
		virtual void showChipInspector ();
		virtual void showGraphicsInspector () { }
		virtual void showInterrupts ();
		virtual void showTraceSettings () { }
		virtual void showHooks ();

		/** Help menu handlers. */
		virtual void openUserGuide ();
		virtual void showCommandReference ();
		virtual void showAbout ();

		private:
		/** Adapts the console command executor to one reusable, non-modal result window. \n
			It formats a snapshot using the command's own formatter and keeps the command text
			for Refresh. It borrows the current Computer only while the emulator is attached. */
		class ResultWindow final : public QDialog, private CommandExecuter
		{
			public:
			ResultWindow (CommandBuilder* commandBuilder, QWidget* parent);

			void setComputer (Computer* computer);
			void showQuery (const QString& title, const std::string& command);

			private:
			void refresh ();
			virtual void manageAnswer (Command* command, const InfoStructure& result) override;
			virtual void manageErrorInExecution 
				(Command* command, const InfoStructure& result) override;

			private:
			QPlainTextEdit* _output;

			// Implementation
			Computer* _computer;
			std::string _command;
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

			QString peripheralName (int id) const;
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

		void requestReset (unsigned int level);
		void createMenus ();

		/** Chooses the initial panel size using the monitor work area and device pixel ratio. */
		void sizeForScreen (const Screen& screen);
		/** Runs a bounded batch through Emulator::runCycle and handles restart requests. */
		void runEmulationSlice ();
		void updateControlActions ();
		void updateDeviceActions ();
		void updatePerformanceStatus ();

		bool routeKey (const QKeyEvent& evnt);
		bool routeMouse (const QMouseEvent& evnt);
		bool mouseWindowPosition (const QMouseEvent& evnt, float& x, float& y) const;
		bool pushKey (SDL_Scancode key, bool pressed) const;
		bool pushMouse (bool movement, bool pressed, float x, float y) const;
		void releasePanelInput ();

		static SDL_Scancode windowsScancode (const QKeyEvent& evnt);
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
		QAction* _runAction; // Owned by the Control menu.
		QAction* _stopAction;
		QAction* _stepInstructionAction;
		QAction* _stepUntilStackAction;
		QAction* _softResetAction;
		QAction* _hardResetAction;
		QAction* _soundAction; // Owned by the Audio menu.
		QAction* _crtEffectAction; // Owned by the View menu.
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
		std::set <SDL_Scancode> _pressedKeys;
		bool _leftButtonPressed;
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
