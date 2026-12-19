#include "ZX81MainWindow.hpp"
#include <CORE/Typewriter.hpp>
#include <SINCLAIR/Datasette.hpp>
#include <ZX81/CommandBuilder.hpp>
#include <ZX81/Datasette.hpp>
#include <ZX81/FileIO.hpp>
#include <ZX81/OSIO.hpp>
#include <ZX81/StdPrinter.hpp>
#include <ZX81/ZX81.hpp>
#include <QtCore/QFileInfo>
#include <QtGui/QColor>
#include <QtGui/QIcon>
#include <QtGui/QPixmap>
#include <QtWidgets/QComboBox>
#include <algorithm>

// ---
ZX81::ZX81MainWindow::ZX81MainWindow ()
	: MCHEmul::QtMainWindow (tr ("ZX80 / ZX81"),
		new ZX81::CommandBuilder (new MCHEmul::StandardCommandBuilder),
		QStringLiteral ("ZX81Emulator_UserGuide.docx")),
	  _machineMenu (addMachineMenu (tr ("ZX80"))),
	  _ulaEventsAction (nullptr)
{
	addQueryAction (*_machineMenu, tr ("ULA Status..."), this, &ZX81MainWindow::showULAStatus);

	_ulaEventsAction = _machineMenu -> addAction (tr ("Show ULA Events"));
	_ulaEventsAction -> setCheckable (true);
	_ulaEventsAction -> setEnabled (false);
	connect (_ulaEventsAction, &QAction::triggered, this, &ZX81MainWindow::toggleULAEvents);
	connect (_machineMenu, &QMenu::aboutToShow, this, &ZX81MainWindow::updateULAEventsAction);

	_machineMenu -> addSeparator ();
	addQueryAction (*_machineMenu, tr ("Display File..."), this, &ZX81MainWindow::showDisplayFile);
	addQueryAction (*_machineMenu, tr ("Character Patterns..."), this, &ZX81MainWindow::showCharacterPatterns);
	addQueryAction (*_machineMenu, tr ("System Variables..."), this, &ZX81MainWindow::showSystemVariables);
	addQueryAction (*_machineMenu, tr ("System Variable..."), this, &ZX81MainWindow::showSystemVariable);
}

// ---
void ZX81::ZX81MainWindow::setMachineType (ZX81::Type type)
{
	_machineMenu -> setTitle (type == ZX81::Type::_ZX80 ? tr ("ZX80") : tr ("ZX81"));

	switch (type)
	{
		case ZX81::Type::_ZX80: setWindowTitle (tr ("ZX80")); break;
		case ZX81::Type::_ZX811: setWindowTitle (tr ("ZX81 (ROM 1)")); break;
		case ZX81::Type::_ZX812: setWindowTitle (tr ("ZX81 (ROM 2)")); break;
		case ZX81::Type::_ZX813: setWindowTitle (tr ("ZX81 (ROM 3)")); break;
	}
}

// ---
void ZX81::ZX81MainWindow::fillGridColors (QComboBox& colors) const
{
	// Keep the ULA palette order because GRIDON uses these indices.
	const std::pair <QString, unsigned int> palette [] =
		{ { tr ("Black"),        0x000000 }, { tr ("White"),        0xffffff },
		  { tr ("Red"),          0xff0000 }, { tr ("Cyan"),         0x00ffff },
		  { tr ("Violet"),       0xff00ff }, { tr ("Green"),        0x00ff00 },
		  { tr ("Blue"),         0x0000ff }, { tr ("Yellow"),       0xffff00 },
		  { tr ("Light Pink"),   0xff007f }, { tr ("Purple"),       0x800080 },
		  { tr ("Orange"),       0xffa500 }, { tr ("Dark Grey"),    0x606060 },
		  { tr ("Light Grey"),   0x8a8a8a }, { tr ("Green Lime"),   0x32c832 },
		  { tr ("Light Blue"),   0x00a0ff }, { tr ("Light Red"),    0xff3333 } };

	QPixmap swatch (16, 16);
	unsigned int index = 0;
	for (const auto& color : palette)
	{
		swatch.fill (QColor::fromRgb (color.second));
		colors.addItem (QIcon (swatch), color.first, index);
		index++;
	}
}

// ---
bool ZX81::ZX81MainWindow::acceptsEmulatedKey (SDL_Scancode key) const
{
	const auto* input = static_cast <const ZX81::InputOSSystem*> (computer () -> inputOSSystem ());

	return (!input -> keystrokesFor (key).empty ());
}

// ---
MCHEmul::QtMainWindow::PeripheralConnectionOptions ZX81::ZX81MainWindow::peripheralConnectionOptions
	(const MCHEmul::Emulator& emulator, int id) const
{
	if (id == SINCLAIR::Datasette::_ID || id == ZX81::DatasetteInjection::_ID)
		return (PeripheralConnectionOptions {
			tr ("Datasette port"), QStringLiteral ("Datasette"), true, { } });

	if (id == ZX81::ThermalPrinterSimulation::_ID)
		return (PeripheralConnectionOptions {
			tr ("Expansion port"), QStringLiteral ("Expansion"), false, { },
			static_cast <const ZX81::SinclairZX81*> (computer ()) -> type () != ZX81::Type::_ZX80 });

	return (MCHEmul::QtMainWindow::peripheralConnectionOptions (emulator, id));
}

// ---
MCHEmul::QtMainWindow::PeripheralFileOptions ZX81::ZX81MainWindow::peripheralFileOptions
	(const MCHEmul::IOPeripheral& peripheral) const
{
	if (const auto* datasette = dynamic_cast <const SINCLAIR::Datasette*> (&peripheral))
	{
		const PeripheralFileFormat tzx { QStringLiteral ("*.tzx"), typeid (SINCLAIR::TZXFileData) };
		PeripheralFileOptions result { tr ("Datasette (Pulse)"), { tzx }, { } };
		const auto& blocks = datasette -> data ()._data;
		if (std::any_of (blocks.begin (), blocks.end (),
			[] (const MCHEmul::DataMemoryBlock& block) { return (!block.bytes ().empty ()); }))
			result._saveFormats.emplace_back (tzx);

		return (result);
	}

	if (dynamic_cast <const ZX81::DatasetteInjection*> (&peripheral) != nullptr)
	{
		const std::type_index programType (typeid (ZX81::OAndPFileData));
		const bool zx80 = static_cast <const ZX81::SinclairZX81*> (computer ()) -> type () == ZX81::Type::_ZX80;
		return (PeripheralFileOptions { tr ("Datasette (Injection)"),
			zx80 ? std::vector <PeripheralFileFormat> {
				{ QStringLiteral ("*.o"), programType }, { QStringLiteral ("*.80"), programType } }
			: std::vector <PeripheralFileFormat> {
				{ QStringLiteral ("*.p"), programType }, { QStringLiteral ("*.81"), programType },
				{ QStringLiteral ("*.p81"), programType } }, { } });
	}

	if (dynamic_cast <const MCHEmul::Typewriter*> (&peripheral) != nullptr)
		return (PeripheralFileOptions { tr ("Typewriter"),
			{ { QStringLiteral ("*.key"), typeid (MCHEmul::KeystrokeData) } }, { } });

	return (MCHEmul::QtMainWindow::peripheralFileOptions (peripheral));
}

// ---
void ZX81::ZX81MainWindow::peripheralFileLoaded (MCHEmul::Emulator& emulator, int id)
{
	auto* typewriter = dynamic_cast <MCHEmul::Typewriter*> (emulator.computer () -> peripheral (id));
	if (typewriter != nullptr)
		typewriter -> executeCommand (MCHEmul::InputOSSystemPeripheral::_PLAY, { });
}

// ---
std::vector <MCHEmul::QtMainWindow::PrinterInfo> ZX81::ZX81MainWindow::connectedPrinters () const
{
	const MCHEmul::Computer* machine = computer ();
	if (machine == nullptr)
		return (std::vector <PrinterInfo> ());

	const auto* printer = dynamic_cast <const ZX81::ThermalPrinterSimulation*>
		(machine -> peripheral (ZX81::ThermalPrinterSimulation::_ID));
	if (printer == nullptr)
		return (std::vector <PrinterInfo> ());

	const MCHEmul::MatrixPrinterEmulation& emulation = printer -> emulation ();
	const QString fileName = QString::fromStdString (emulation.printerFileName ());
	return (std::vector <PrinterInfo> { PrinterInfo { printer -> id (), -1, tr ("ZX Printer"),
		fileName.isEmpty () ? QString () : QFileInfo (fileName).absoluteFilePath (),
		emulation.canFinishPage () } });
}

//-----
// ---
void ZX81::ZX81MainWindow::toggleULAEvents (bool enabled)
{
	executeMachineCommand (enabled ? "ULAEVENTS ON" : "ULAEVENTS OFF");
	updateULAEventsAction ();
}

// ---
void ZX81::ZX81MainWindow::updateULAEventsAction ()
{
	const auto* machine = static_cast <const ZX81::SinclairZX81*> (computer ());
	const ZX81::ULA* ula = (machine == nullptr) ? nullptr : machine -> ula ();

	_ulaEventsAction -> setEnabled (ula != nullptr);
	_ulaEventsAction -> setChecked (ula != nullptr && ula -> showEvents ());
}

// ---
void ZX81::ZX81MainWindow::showSystemVariable ()
{
	const auto* machine = static_cast <const ZX81::SinclairZX81*> (computer ());
	if (machine == nullptr)
		return;

	QStringList names;
	for (const auto& variable : machine -> systemVariables ())
		names.append (QString::fromStdString (variable.first));

	showChoiceCommandResult (tr ("System Variable"), "SYSVAR", names);
}
//-----
