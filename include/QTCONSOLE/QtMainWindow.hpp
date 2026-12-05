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
#include <QAction>
#include <QtWidgets/QMainWindow>
#include <QtWidgets/QMenu>
#include <set>

class QKeyEvent;
class QLabel;
class QMouseEvent;
class QTimer;

namespace MCHEmul
{
	class Computer;
	class Emulator;
	class Screen;

	class QtMainWindow : public QMainWindow
	{
		public:
		explicit QtMainWindow (const QString& title);

		/** A borrowed native handle. The panel must outlive the emulator's screen. */
		void* screenWindow ();
		/** Borrow an initialized emulator. Detach it before destroying it. */
		void setEmulator (Emulator* emulator);
		void startEmulation ();

		protected:
		virtual bool eventFilter (QObject* object, QEvent* evnt) override;
		virtual bool acceptsEmulatedKey (SDL_Scancode key) const = 0;
		virtual bool acceptsEmulatedMouse () const
							{ return (false); }

		const Computer* computer () const;
		QMenu& inputMenu ()
							{ return (*_inputMenu); }
		QMenu& audioMenu ()
							{ return (*_audioMenu); }
		QMenu& debugMenu ()
							{ return (*_debugMenu); }
		template <typename Window>
		inline void addPendingAction (QMenu& menu, const QString& text, Window* window,
			void (Window::*handler) ());

		/** File menu handlers reserved for implementation. */
		virtual void connectPeripheral () { }
		virtual void loadFile () { }
		virtual void saveFileAs () { }
		virtual void exitApplication () { }

		/** Control menu handlers. */
		virtual void runEmulation ();
		virtual void stopEmulation ();
		virtual void stepInstruction () { }
		virtual void stepUntilStack () { }
		virtual void restartEmulation () { }
		virtual void showSpeedSettings () { }

		/** Device management handlers. */
		virtual void showConnectedDevices () { }
		virtual void disconnectPeripheral () { }
		virtual void showDiskDrives () { }
		virtual void showDatasette () { }
		virtual void showCartridge () { }
		virtual void showPrinters () { }
		virtual void assignJoystick () { }
		virtual void toggleSound () { }

		/** Display and capture handlers. */
		virtual void toggleCRTEffect () { }
		virtual void configureGrid () { }
		virtual void saveScreenshot () { }

		/** Debug tool handlers. */
		virtual void showCPUInspector () { }
		virtual void editCPURegister () { }
		virtual void setProgramCounter () { }
		virtual void showMemoryInspector () { }
		virtual void decompileMemory () { }
		virtual void analyzeMemory () { }
		virtual void showBreakpoints () { }
		virtual void showChipInspector () { }
		virtual void showGraphicsInspector () { }
		virtual void showInterrupts () { }
		virtual void showTraceSettings () { }
		virtual void showHooks () { }

		/** Help menu handlers. */
		virtual void openUserGuide () { }
		virtual void showCommandReference () { }
		virtual void showAbout () { }

		private:
		void createMenus ();

		void sizeForScreen (const Screen& screen);
		void runEmulationSlice ();
		void updateControlActions ();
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
		QWidget* _screenPanel; // Owned by QMainWindow.
		QLabel* _performanceLabel; // Owned by the status bar.
		QAction* _runAction; // Owned by the Control menu.
		QAction* _stopAction;
		QMenu* _inputMenu; // Owned by the Devices menu.
		QMenu* _audioMenu;
		QMenu* _debugMenu; // Owned by the menu bar.
		QTimer* _emulationTimer; // Owned by the window.
		Emulator* _emulator;
		const Screen* _inputScreen;

		// Implementation
		std::set <SDL_Scancode> _pressedKeys;
		bool _leftButtonPressed;
		static thread_local bool _pushingPanelInput;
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
}

#endif

// End of the file
/*@}*/
