// Qt handles the Windows entry point and message loop for the embedded screen.
#if MCHEMUL_SDL_VERSION == 2
#define SDL_MAIN_HANDLED
#endif

#include "ZX81MainWindow.hpp"
#include <ZX81/ZX81Emulator.hpp>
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
	ZX81::ZX81MainWindow window;

#if MCHEMUL_SDL_VERSION == 2
	SDL_SetMainReady ();
#endif

	MCHEmul::LogSystem::_LOGSYSTEM -> addLogChannel
		(new MCHEmul::LogFileChannel (0, "./ZX81EmulatorQt.log", 10000));
	MCHEmul::LogSystem::_LOGSYSTEM -> setDefaultChannelId (0);
	MCHEmul::FormatterBuilder::instance ({ "./ZX81.fmt" });

	SDL_SetHint (SDL_HINT_WINDOWS_ENABLE_MESSAGELOOP, "0");

	void* nativeWindow = window.screenWindow ();
	ZX81::ZX81Emulator emulator
		(MCHEmul::CommandLineArguments (argc, argv), nullptr, nativeWindow);
	if (emulator.helpNeeded ())
	{
		std::ostringstream parameters;
		emulator.printOutParameters (parameters);
		QMessageBox::information (&window, window.windowTitle (),
			QString::fromStdString (parameters.str ()));

		return (0);
	}

	if (nativeWindow == nullptr || !emulator || !emulator.initialize ())
	{
		QMessageBox::critical (&window, window.windowTitle (), QObject::tr (
			"Could not initialize the ZX80/ZX81. See ZX81EmulatorQt.log and check the BIOS directory."));

		return (1);
	}

	window.setMachineType (static_cast <const ZX81::SinclairZX81*> (emulator.computer ()) -> type ());
	window.show ();
	window.setEmulator (&emulator);
	window.startEmulation ();

	const int result = app.exec ();

	window.setEmulator (nullptr);

	return (result);
}
