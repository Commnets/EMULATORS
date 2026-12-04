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

#include <CORE/SDL.hpp>
#include <QtWidgets/QMainWindow>
#include <set>

class QAction;
class QKeyEvent;
class QLabel;
class QMenu;
class QMouseEvent;

namespace MCHEmul
{
	class Computer;
	class Emulator;
	class Screen;
}

namespace C64
{
	class InputOSSystem;

	class C64MainWindow final : public QMainWindow
	{
		public:
		C64MainWindow ();

		/** A borrowed native handle. The panel must outlive the emulator's screen. */
		void* screenWindow ();
		/** Set the initial host geometry after the native panel has been created. */
		void sizeForScreen (const MCHEmul::Screen& screen);

		/** Run a bounded slice. Returns false when emulation has ended. */
		bool runEmulationSlice (MCHEmul::Emulator& emulator);

		void setInput (InputOSSystem* input, const MCHEmul::Screen* screen);
		void setControlComputer (MCHEmul::Computer* computer);

		protected:
		virtual bool eventFilter (QObject* object, QEvent* evnt) override;

		private:
		void createMenus ();
		void addPendingAction (QMenu& menu, const QString& text,
			void (C64MainWindow::*handler) ());

		void runEmulation ();
		void stopEmulation ();
		void updateControlActions ();
		void updatePerformanceStatus ();

		bool routeKey (const QKeyEvent& evnt);
		bool routeMouse (const QMouseEvent& evnt);
		bool mouseWindowPosition (const QMouseEvent& evnt, float& x, float& y) const;
		bool pushKey (SDL_Scancode key, bool pressed) const;
		bool pushMouse (bool movement, bool pressed, float x, float y) const;
		void releasePanelInput ();

		/** File menu handlers reserved for implementation. */
		void connectPeripheral () { }
		void loadFile () { }
		void saveFileAs () { }
		void exitApplication () { }

		/** Additional Control menu handlers. */
		void restartEmulation () { }
		void showSpeedSettings () { }

		/** Device management handlers. */
		void showConnectedDevices () { }
		void showDiskDrives () { }
		void showDatasette () { }
		void showCartridge () { }
		void showPrinters () { }
		void assignJoystick () { }
		void configurePaddles () { }
		void configureLightPen () { }
		void toggleSound () { }
		void selectSIDBackend () { }

		/** Display and capture handlers. */
		void toggleCRTEffect () { }
		void configureGrid () { }
		void saveScreenshot () { }

		/** Debug tool handlers. */
		void showCPUInspector () { }
		void showMemoryInspector () { }
		void showBreakpoints () { }
		void showChipInspector () { }
		void showGraphicsInspector () { }
		void showInterrupts () { }
		void showTraceSettings () { }
		void showHooks () { }

		/** Help menu handlers. */
		void openUserGuide () { }
		void showCommandReference () { }
		void showAbout () { }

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
		MCHEmul::Computer* _controlComputer;
		InputOSSystem* _input;
		const MCHEmul::Screen* _inputScreen;

		// Implementation
		std::set <SDL_Scancode> _pressedKeys;
		bool _leftButtonPressed;
		static thread_local bool _pushingPanelInput;
	};
}

#endif

// End of the file
/*@}*/
