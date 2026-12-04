// Qt owns the Windows entry point for this application.
#if MCHEMUL_SDL_VERSION == 2
#define SDL_MAIN_HANDLED
#endif

#include "C64MainWindow.hpp"
#include <CORE/Computer.hpp>
#include <CORE/SDL.hpp>
#include <C64/C64Emulator.hpp>
#include <C64/OSIO.hpp>
#include <C64/Screen.hpp>
#include <QtCore/QFileInfo>
#include <QtCore/QTimer>
#include <QtCore/QtGlobal>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QFileIconProvider>
#include <QtWidgets/QMessageBox>

int main (int argc, char* argv[])
{
	// Qt 5 needs high-DPI scaling configured before the application is created.
#if QT_VERSION < QT_VERSION_CHECK (6, 0, 0)
	QApplication::setAttribute (Qt::AA_EnableHighDpiScaling);
	QApplication::setHighDpiScaleFactorRoundingPolicy (
		Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
#endif

	// Read the embedded executable icon before creating the window that will host SDL.
	QApplication app (argc, argv);
	QApplication::setWindowIcon (
		QFileIconProvider ().icon (QFileInfo (QApplication::applicationFilePath ())));
	C64::C64MainWindow window;

#if MCHEMUL_SDL_VERSION == 2
	// SDL2 must be told that Qt has already handled application startup.
	SDL_SetMainReady ();
#endif

	// Logging and formatters must be in place before the emulator initializes.
	MCHEmul::LogSystem::_LOGSYSTEM -> addLogChannel
		(new MCHEmul::LogFileChannel (0, "./C64EmulatorQt.log", 10000));
	MCHEmul::LogSystem::_LOGSYSTEM -> setDefaultChannelId (0);
	MCHEmul::FormatterBuilder::instance ({ "./C64.fmt" });

	// Qt owns the Windows message loop. SDL retains its input event queue.
	SDL_SetHint (SDL_HINT_WINDOWS_ENABLE_MESSAGELOOP, "0");

	// SDL sees the borrowed child window as unfocused. Use Qt's application focus
	// to allow joystick input while the emulator is in the foreground.
	const auto updateJoystickFocus = [] (Qt::ApplicationState state)
		{
			SDL_SetHint (SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS,
				state == Qt::ApplicationActive ? "1" : "0");
		};
	QObject::connect (&app, &QGuiApplication::applicationStateChanged, &app, updateJoystickFocus);
	updateJoystickFocus (app.applicationState ());

	// The emulator borrows the native panel handle. The Qt window outlives it.
	C64::C64Emulator emulator (MCHEmul::CommandLineArguments (argc, argv), nullptr, window.screenWindow ());
	if (!emulator || !emulator.initialize ())
	{
		QMessageBox::critical (&window, window.windowTitle (),
			QObject::tr ("Could not initialize the C64. See C64EmulatorQt.log and check the BIOS directory."));

		return (1);
	}

	// Size the Qt panel from the selected PAL or NTSC screen before showing it.
	const auto* screen = static_cast <const C64::Screen*> (
		emulator.computer () -> device (C64::Screen::_ID));
	window.sizeForScreen (*screen);
	window.show ();

	// Enable panel input once Qt and SDL share the native window.
	window.setInput (static_cast <C64::InputOSSystem*> (
		emulator.computer () -> inputOSSystem ()), screen);

	// Control schedules the same computer actions as the console commands.
	window.setControlComputer (emulator.computer ());

	// Run SDL input, video and the emulation on Qt's main thread in short slices.
	// The local timer is destroyed before the emulator it references.
	QTimer emulationTimer;
	emulationTimer.setTimerType (Qt::PreciseTimer);
	QObject::connect (&emulationTimer, &QTimer::timeout, &window,
		[&app, &window, &emulator, &emulationTimer] ()
		{
			if (window.runEmulationSlice (emulator))
				return;

			// A terminal cycle may indicate an SDL quit request or a machine error.
			emulationTimer.stop ();
			app.exit (emulator.computer () -> error () == MCHEmul::_NOERROR ? 0 : 1);
		});

	// The computer clock regulates emulated speed. The timer only schedules work for Qt.
	emulator.computer () -> startsSpeedClock ();
	emulationTimer.start (1);

	const int result = app.exec ();

	// Stop dispatch and detach the window from the emulator before it is destroyed.
	emulationTimer.stop ();
	window.setControlComputer (nullptr);
	window.setInput (nullptr, nullptr);

	return (result);
}
