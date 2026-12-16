// Qt handles the Windows entry point and message loop for the embedded screen.
#if MCHEMUL_SDL_VERSION == 2
#define SDL_MAIN_HANDLED
#endif

#include "MSXMainWindow.hpp"
#include <MSX/MSXEmulator.hpp>
#include <QtCore/QFileInfo>
#include <QtCore/QtGlobal>
#include <QtWidgets/QApplication>
#include <QtWidgets/QFileIconProvider>
#include <QtWidgets/QMessageBox>
#include <sstream>

int main (int argc, char* argv[])
{
#if QT_VERSION < QT_VERSION_CHECK (6, 0, 0)
	QApplication::setAttribute (Qt::AA_EnableHighDpiScaling);
	QApplication::setHighDpiScaleFactorRoundingPolicy (
		Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
#endif

	QApplication app (argc, argv);
	QApplication::setWindowIcon (
		QFileIconProvider ().icon (QFileInfo (QApplication::applicationFilePath ())));
	// The panel's native window must outlive the emulator's SDL screen.
	MSX::MSXMainWindow window;

#if MCHEMUL_SDL_VERSION == 2
	SDL_SetMainReady ();
#endif

	MCHEmul::LogSystem::_LOGSYSTEM -> addLogChannel
		(new MCHEmul::LogFileChannel (0, "./MSXEmulatorQt.log", 10000));
	MCHEmul::LogSystem::_LOGSYSTEM -> setDefaultChannelId (0);
	MCHEmul::FormatterBuilder::instance ({ "./MSX.fmt" });

	SDL_SetHint (SDL_HINT_WINDOWS_ENABLE_MESSAGELOOP, "0");
	// SDL sees the borrowed panel as unfocused. Follow Qt's application focus.
	const auto updateJoystickFocus = [] (Qt::ApplicationState state)
		{ SDL_SetHint (SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS,
			(state == Qt::ApplicationActive) ? "1" : "0"); };
	QObject::connect (&app, &QGuiApplication::applicationStateChanged, &app, updateJoystickFocus);
	updateJoystickFocus (app.applicationState ());

	void* nativeWindow = window.screenWindow ();
	MSX::MSXEmulator emulator
		(MCHEmul::CommandLineArguments (argc, argv), nullptr, nativeWindow);
	if (emulator.helpNeeded ())
	{
		std::ostringstream parameters;
		emulator.printOutParameters (parameters);
		QMessageBox::information (&window, window.windowTitle (),
			QString::fromStdString (parameters.str ()));

		return (0);
	}

	// The SVI738 cannot create its video and sound chips yet.
	if (dynamic_cast <const MSX::SVI738*> (emulator.model ()) != nullptr)
	{
		QMessageBox::critical (&window, window.windowTitle (), QObject::tr (
			"The SVI738 model is not implemented yet."));

		return (1);
	}

	if (nativeWindow == nullptr || !emulator || !emulator.initialize ())
	{
		QMessageBox::critical (&window, window.windowTitle (), QObject::tr (
			"Could not initialize the MSX. See MSXEmulatorQt.log and check the BIOS directory."));

		return (1);
	}

	window.setMachineName (emulator.model () -> name ());
	window.show ();
	window.setEmulator (&emulator);
	window.startEmulation ();

	const int result = app.exec ();

	window.setEmulator (nullptr);

	return (result);
}
