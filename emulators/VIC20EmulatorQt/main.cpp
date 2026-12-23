// Keep the entry point here so QApplication can start before SDL.
#if MCHEMUL_SDL_VERSION == 2
#define SDL_MAIN_HANDLED
#endif

#include "VIC20MainWindow.hpp"
#include <CORE/Computer.hpp>
#include <CORE/SDL.hpp>
#include <VIC20/VIC20Emulator.hpp>
#include <QtCore/QFileInfo>
#include <QtCore/QtGlobal>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QFileIconProvider>
#include <QtWidgets/QMessageBox>

int main (int argc, char* argv[])
{
	// Qt 5 needs high-DPI settings before QApplication exists. Preserving fractional
	// scale factors lets QtMainWindow fit the SDL panel to the actual monitor.
#if QT_VERSION < QT_VERSION_CHECK (6, 0, 0)
	QApplication::setAttribute (Qt::AA_EnableHighDpiScaling);
	QApplication::setHighDpiScaleFactorRoundingPolicy (
		Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
#endif

	// QApplication owns the Windows message loop for the lifetime of the emulator.
	QApplication app (argc, argv);
	// Read the embedded executable icon before creating the window that will host SDL.
	QApplication::setWindowIcon (
		QFileIconProvider ().icon (QFileInfo (QApplication::applicationFilePath ())));
	// Declare the host first so destruction later releases SDL before the Qt panel.
	VIC20::VIC20MainWindow window;

#if MCHEMUL_SDL_VERSION == 2
	// Tell SDL2 that application startup has already been handled by Qt.
	SDL_SetMainReady ();
#endif

	// Initialize logging before a BIOS or device can report an error.
	// The inspectors share VIC20.fmt with the console, so load it at startup.
	MCHEmul::LogSystem::_LOGSYSTEM -> addLogChannel
		(new MCHEmul::LogFileChannel (0, "./VIC20EmulatorQt.log", 10000));
	MCHEmul::LogSystem::_LOGSYSTEM -> setDefaultChannelId (0);
	MCHEmul::FormatterBuilder::instance ({ "./VIC20.fmt" });

	// Leave native message dispatch to Qt. The panel forwards accepted input to
	// the SDL queue, which the emulator polls during its I/O cycle.
	SDL_SetHint (SDL_HINT_WINDOWS_ENABLE_MESSAGELOOP, "0");

	// Allow joystick input while the application is in the foreground.
	const auto updateJoystickFocus = [] (Qt::ApplicationState state)
		{ SDL_SetHint (SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS,
			(state == Qt::ApplicationActive) ? "1" : "0"); };
	QObject::connect (&app, &QGuiApplication::applicationStateChanged, &app, updateJoystickFocus);
	updateJoystickFocus (app.applicationState ());

	VIC20::VIC20Emulator emulator (MCHEmul::CommandLineArguments (argc, argv), nullptr, window.screenWindow ());
	if (emulator.helpNeeded ())
	{
		window.showStartupHelp (emulator);

		return (0);
	}

	if (!emulator || !emulator.initialize ())
	{
		QMessageBox::critical (&window, window.windowTitle (),
			QObject::tr ("Could not initialize the VIC20. See VIC20EmulatorQt.log and check the BIOS directory."));

		return (1);
	}

	// Show the window before scheduling the first slice so the frame and screen
	// scale are available when QtMainWindow sizes the panel.
	window.show ();
	window.setEmulator (&emulator);
	window.startEmulation ();

	const int result = app.exec ();

	// Detach the timer and input filter before destroying the emulator.
	window.setEmulator (nullptr);

	return (result);
}
