// Qt owns the Windows entry point for this application.
#if MCHEMUL_SDL_VERSION == 2
#define SDL_MAIN_HANDLED
#endif

#include "C64MainWindow.hpp"
#include <CORE/Computer.hpp>
#include <CORE/SDL.hpp>
#include <C64/C64Emulator.hpp>
#include <QtCore/QFileInfo>
#include <QtCore/QtGlobal>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QFileIconProvider>
#include <QtWidgets/QMessageBox>

int main (int argc, char* argv[])
{
	// Qt 5 (in win32 configurations is used)...
	// ...needs high-DPI scaling configured before the application is created.
#if QT_VERSION < QT_VERSION_CHECK (6, 0, 0)
	QApplication::setAttribute (Qt::AA_EnableHighDpiScaling);
	QApplication::setHighDpiScaleFactorRoundingPolicy (
		Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
#endif

	// The QT Application is the QT object that owns the Windows message loop. 
	// SDL2 and SDL3 must be initialized after it.
	QApplication app (argc, argv);
	// Read the embedded executable icon before creating the window that will host SDL.
	QApplication::setWindowIcon (
		QFileIconProvider ().icon (QFileInfo (QApplication::applicationFilePath ())));
	// The C64MainWindow is the Qt window that hosts the SDL panel. It must outlive the emulator.
	C64::C64MainWindow window;

#if MCHEMUL_SDL_VERSION == 2
	// SDL2 must be told that Qt has already handled application startup.
	SDL_SetMainReady ();
#endif

	// Logging and formatters must be in place before the emulator initializes.
	// This part is the same than in any other type of emulator...
	MCHEmul::LogSystem::_LOGSYSTEM -> addLogChannel
		(new MCHEmul::LogFileChannel (0, "./C64EmulatorQt.log", 10000));
	MCHEmul::LogSystem::_LOGSYSTEM -> setDefaultChannelId (0);
	MCHEmul::FormatterBuilder::instance ({ "./C64.fmt" });

	// Qt owns the Windows message loop. SDL retains its input event queue.
	SDL_SetHint (SDL_HINT_WINDOWS_ENABLE_MESSAGELOOP, "0");

	// SDL sees the borrowed child window as unfocused. Use Qt's application focus
	// to allow joystick input while the emulator is in the foreground.
	const auto updateJoystickFocus = [] (Qt::ApplicationState state)
		{ SDL_SetHint (SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS,
			(state == Qt::ApplicationActive) ? "1" : "0"); };
	QObject::connect (&app, &QGuiApplication::applicationStateChanged, &app, updateJoystickFocus);
	updateJoystickFocus (app.applicationState ());

	// The emulator borrows the native panel handle. 
	// The Qt window outlives it.
	C64::C64Emulator emulator 
		(MCHEmul::CommandLineArguments (argc, argv), nullptr, window.screenWindow ());
	if (!emulator || !emulator.initialize ())
	{
		QMessageBox::critical (&window, window.windowTitle (),
			QObject::tr ("Could not initialize the C64. See C64EmulatorQt.log and check the BIOS directory."));

		return (1);
	}

	// The window schedules its first layout and emulation cycle on the Qt event loop.
	window.show ();
	window.setEmulator (&emulator);
	window.startEmulation ();

	const int result = app.exec ();

	// Detach before the emulator destroys the SDL window associated with the panel.
	window.setEmulator (nullptr);

	return (result);
}
