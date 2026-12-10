#include "ZXSpectrumMainWindow.hpp"
#include <CORE/Computer.hpp>
#include <CORE/Typewriter.hpp>
#include <SINCLAIR/Datasette.hpp>
#include <SINCLAIR/FileIO.hpp>
#include <ZXSpectrum/CommandBuilder.hpp>
#include <ZXSpectrum/Datasette.hpp>
#include <ZXSpectrum/FileIO.hpp>
#include <ZXSpectrum/OSIO.hpp>
#include <ZXSpectrum/StdPrinter.hpp>
#include <ZXSpectrum/ULA.hpp>
#include <ZXSpectrum/ZXSpectrum.hpp>
#include <QtCore/QFileInfo>
#include <QtGui/QColor>
#include <QtGui/QIcon>
#include <QtGui/QPixmap>
#include <QtWidgets/QComboBox>
#include <algorithm>
#include <utility>

// ---
ZXSPECTRUM::ZXSpectrumMainWindow::ZXSpectrumMainWindow ()
	: MCHEmul::QtMainWindow (tr ("ZX Spectrum"),
		new ZXSPECTRUM::CommandBuilder (new MCHEmul::StandardCommandBuilder),
		QStringLiteral ("ZXSpectrumEmulator_UserGuide.docx")),
	  _ulaEventsAction (nullptr)
{
	QMenu* spectrum = addMachineMenu (tr ("ZX Spectrum"));
	addQueryAction (*spectrum, tr ("ULA Status..."), this, &ZXSpectrumMainWindow::showULAStatus);

	_ulaEventsAction = spectrum -> addAction (tr ("Show ULA Events"));
	_ulaEventsAction -> setCheckable (true);
	_ulaEventsAction -> setEnabled (false);
	connect (_ulaEventsAction, &QAction::triggered,
		this, &ZXSpectrumMainWindow::toggleULAEvents);
	connect (spectrum, &QMenu::aboutToShow,
		this, &ZXSpectrumMainWindow::updateULAEventsAction);

	spectrum -> addSeparator ();
	addQueryAction (*spectrum, tr ("Screen Memory..."),
		this, &ZXSpectrumMainWindow::showScreenMemory);
	addQueryAction (*spectrum, tr ("Colour Attributes..."),
		this, &ZXSpectrumMainWindow::showColourAttributes);
	addQueryAction (*spectrum, tr ("Character Patterns..."),
		this, &ZXSpectrumMainWindow::showCharacterPatterns);
	addQueryAction (*spectrum, tr ("System Variables..."),
		this, &ZXSpectrumMainWindow::showSystemVariables);
	addQueryAction (*spectrum, tr ("System Variable..."),
		this, &ZXSpectrumMainWindow::showSystemVariable);
}

// ---
bool ZXSPECTRUM::ZXSpectrumMainWindow::acceptsEmulatedKey (SDL_Scancode key) const
{
	const auto* input = static_cast <const ZXSPECTRUM::InputOSSystem*> (computer () -> inputOSSystem ());

	return (!input -> keystrokesFor (key).empty ());
}

// ---
MCHEmul::QtMainWindow::PeripheralConnectionOptions
	ZXSPECTRUM::ZXSpectrumMainWindow::peripheralConnectionOptions
		(const MCHEmul::Emulator&, int id) const
{
	if (id == SINCLAIR::Datasette::_ID || id == ZXSPECTRUM::DatasetteInjection::_ID)
		return (PeripheralConnectionOptions {
			tr ("Datasette port"), QStringLiteral ("Datasette"), true, { } });

	if (id == ZXSPECTRUM::ThermalPrinterSimulation::_ID)
		return (PeripheralConnectionOptions {
			tr ("Expansion port"), QStringLiteral ("Expansion"), false, { } });

	return (PeripheralConnectionOptions { });
}

// ---
MCHEmul::QtMainWindow::PeripheralFileOptions
	ZXSPECTRUM::ZXSpectrumMainWindow::peripheralFileOptions
		(const MCHEmul::IOPeripheral& peripheral) const
{
	const PeripheralFileFormat tzx { QStringLiteral ("*.tzx"), typeid (SINCLAIR::TZXFileData) };

	const auto* datasette = dynamic_cast <const SINCLAIR::Datasette*> (&peripheral);
	if (datasette != nullptr)
	{
		PeripheralFileOptions result { tr ("Datasette (Pulse)"), { tzx }, { } };
		const auto& blocks = datasette -> data ()._data;
		if (std::any_of (blocks.begin (), blocks.end (),
			[] (const MCHEmul::DataMemoryBlock& block) { return (!block.bytes ().empty ()); }))
			result._saveFormats.emplace_back (tzx);

		return (result);
	}

	if (dynamic_cast <const ZXSPECTRUM::DatasetteInjection*> (&peripheral) != nullptr)
		return (PeripheralFileOptions { tr ("Datasette (Injection)"),
			{ { QStringLiteral ("*.tap"), typeid (ZXSPECTRUM::TAPFileData) }, tzx }, { } });

	if (dynamic_cast <const MCHEmul::Typewriter*> (&peripheral) != nullptr)
		return (PeripheralFileOptions { tr ("Typewriter"),
			{ { QStringLiteral ("*.key"), typeid (MCHEmul::KeystrokeData) } }, { } });

	return (MCHEmul::QtMainWindow::peripheralFileOptions (peripheral));
}

// ---
void ZXSPECTRUM::ZXSpectrumMainWindow::peripheralFileLoaded (MCHEmul::Emulator& emulator, int id)
{
	auto* typewriter = dynamic_cast <MCHEmul::Typewriter*> (emulator.computer () -> peripheral (id));
	if (typewriter != nullptr)
		typewriter -> executeCommand (MCHEmul::InputOSSystemPeripheral::_PLAY, { });
}

// ---
std::vector <MCHEmul::QtMainWindow::PrinterInfo>
	ZXSPECTRUM::ZXSpectrumMainWindow::connectedPrinters () const
{
	std::vector <PrinterInfo> result;
	const MCHEmul::Computer* machine = computer ();
	if (machine == nullptr)
		return (result);

	const auto* printer = dynamic_cast <const ZXSPECTRUM::ThermalPrinterSimulation*>
		(machine -> peripheral (ZXSPECTRUM::ThermalPrinterSimulation::_ID));
	if (printer == nullptr)
		return (result);

	const MCHEmul::MatrixPrinterEmulation& emulation = printer -> emulation ();
	const QString fileName = QString::fromStdString (emulation.printerFileName ());
	result.emplace_back (PrinterInfo { printer -> id (), -1, tr ("ZX Printer"),
		fileName.isEmpty () ? QString () : QFileInfo (fileName).absoluteFilePath (),
		emulation.canFinishPage () });

	return (result);
}

// ---
void ZXSPECTRUM::ZXSpectrumMainWindow::fillGridColors (QComboBox& colors) const
{
	// Keep the ULA palette order because GRIDON uses these indices.
	const std::pair <QString, unsigned int> palette [] =
		{ { tr ("Black"),         0x000000 }, { tr ("Blue"),           0x0100ce },
		  { tr ("Red"),           0xcf0100 }, { tr ("Magenta"),        0xcf01ce },
		  { tr ("Green"),         0x00cf15 }, { tr ("Cyan"),           0x01cfcf },
		  { tr ("Yellow"),        0xcfcf15 }, { tr ("White"),          0xcfcfcf },
		  { tr ("Bright Black"),  0x000000 }, { tr ("Bright Blue"),    0x0200fd },
		  { tr ("Bright Red"),    0xff0201 }, { tr ("Bright Magenta"), 0xff02fd },
		  { tr ("Bright Green"),  0x00ff1c }, { tr ("Bright Cyan"),    0x02ffff },
		  { tr ("Bright Yellow"), 0xffff1d }, { tr ("Bright White"),   0xffffff } };

	QPixmap swatch (16, 16);
	unsigned int index = 0;
	for (const auto& color : palette)
	{
		swatch.fill (QColor::fromRgb (color.second));
		colors.addItem (QIcon (swatch), color.first, index);
		index++;
	}
}

//-----
// ---
void ZXSPECTRUM::ZXSpectrumMainWindow::toggleULAEvents (bool enabled)
{
	executeMachineCommand (enabled ? "ULAEVENTS ON" : "ULAEVENTS OFF");
	updateULAEventsAction ();
}

// ---
void ZXSPECTRUM::ZXSpectrumMainWindow::updateULAEventsAction ()
{
	const auto* machine = dynamic_cast <const ZXSPECTRUM::SinclairZXSpectrum*> (computer ());
	const ZXSPECTRUM::ULA* ula = (machine == nullptr) ? nullptr : machine -> ula ();

	_ulaEventsAction -> setEnabled (ula != nullptr);
	_ulaEventsAction -> setChecked (ula != nullptr && ula -> showEvents ());
}

// ---
void ZXSPECTRUM::ZXSpectrumMainWindow::showCharacterPatterns ()
{
	showIndexedCommandResult (tr ("Character Patterns"), "CHARSDRAW", 0, 95);
}

// ---
void ZXSPECTRUM::ZXSpectrumMainWindow::showSystemVariable ()
{
	const auto* machine = dynamic_cast <const ZXSPECTRUM::SinclairZXSpectrum*> (computer ());
	if (machine == nullptr)
		return;

	QStringList names;
	for (const auto& variable : machine -> systemVariables ())
		names.append (QString::fromStdString (variable.first));

	showChoiceCommandResult (tr ("System Variable"), "SYSVAR", names);
}
//-----
