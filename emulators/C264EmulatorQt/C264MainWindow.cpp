#include "C264MainWindow.hpp"
#include <C264/1531Datasette.hpp>
#include <C264/1541Disk.hpp>
#include <C264/Cartridge.hpp>
#include <C264/CommandBuilder.hpp>
#include <C264/OSIO.hpp>
#include <C264/StdSerialPrinter.hpp>
#include <COMMODORE/Computer.hpp>
#include <COMMODORE/FileIO.hpp>
#include <CORE/IOPBuilder.hpp>
#include <CORE/MatrixPrinterEmulation.hpp>
#include <CORE/StdCommandBld.hpp>
#include <CORE/Typewriter.hpp>
#include <EMULATORS/Emulator.hpp>
#include <QtCore/QFileInfo>
#include <QtGui/QColor>
#include <QtGui/QIcon>
#include <QtGui/QPixmap>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QFormLayout>
#include <algorithm>

// ---
C264::C264MainWindow::C264MainWindow ()
	: MCHEmul::QtMainWindow (tr ("Commodore 264"),
		new C264::CommandBuilder (new MCHEmul::StandardCommandBuilder),
		QStringLiteral ("C264Emulator_UserGuide.docx")),
	  _machineMenu (addMachineMenu (tr ("C264"))),
	  _tedEventsAction (nullptr)
{
	addQueryAction (*_machineMenu, tr ("TED..."), this, &C264MainWindow::showTEDStatus);
	_tedEventsAction = _machineMenu -> addAction (tr ("TED Events"));
	_tedEventsAction -> setCheckable (true);
	_tedEventsAction -> setEnabled (false);
	connect (_tedEventsAction, &QAction::triggered, this, &C264MainWindow::toggleTEDEvents);
	connect (_machineMenu, &QMenu::aboutToShow, this, &C264MainWindow::updateTEDEventsAction);

	_machineMenu -> addSeparator ();
	addQueryAction (*_machineMenu, tr ("Screen Memory..."), this, &C264MainWindow::showScreenMemory);
	addQueryAction (*_machineMenu, tr ("Attribute Memory..."), this, &C264MainWindow::showAttributeMemory);
	addQueryAction (*_machineMenu, tr ("Bitmap Memory..."), this, &C264MainWindow::showBitmapMemory);
	addQueryAction (*_machineMenu, tr ("Draw Characters..."), this, &C264MainWindow::showCharacters);
}

// ---
void C264::C264MainWindow::setMachineType (Type type)
{
	QString model;
	switch (type)
	{
		case Type::_C16:    model = tr ("C16"); break;
		case Type::_C116:   model = tr ("C116"); break;
		case Type::_CPLUS4: model = tr ("Plus/4"); break;
	}

	_machineMenu -> setTitle (model);
	setWindowTitle (tr ("Commodore %1").arg (model));
}

// ---
void C264::C264MainWindow::toggleTEDEvents (bool enabled)
{
	executeMachineCommand (enabled ? "TEDEVENTS ON" : "TEDEVENTS OFF");
	updateTEDEventsAction ();
}

// ---
void C264::C264MainWindow::updateTEDEventsAction ()
{
	const auto* machine = dynamic_cast <const COMMODORE::Computer*> (computer ());
	const auto* ted = machine == nullptr ? nullptr : machine -> ted ();
	_tedEventsAction -> setEnabled (ted != nullptr);
	_tedEventsAction -> setChecked (ted != nullptr && ted -> drawOtherEventsEnabled ());
}

// ---
bool C264::C264MainWindow::acceptsEmulatedKey (SDL_Scancode key) const
{
	const auto* machine = computer ();
	if (machine == nullptr)
		return (false);

	const auto* input = static_cast <const C264::InputOSSystem*> (machine -> inputOSSystem ());
	return (input != nullptr && !input -> keystrokesFor (key).empty ());
}

// ---
void C264::C264MainWindow::joystickAssignmentChanged
	(MCHEmul::Emulator& emulator, int oldId, int)
{
	if ((oldId != 0 && oldId != 1) || emulator.computer () == nullptr)
		return;

	auto* input = emulator.computer () -> inputOSSystem ();
	if (input == nullptr)
		return;

	// ASSIGNJOY has already changed the mapping. Notify the old emulated port directly.
	input -> notify (MCHEmul::Event (MCHEmul::InputOSSystem::_JOYSTICKMOVED, 0,
		std::make_shared <MCHEmul::InputOSSystem::JoystickMovementEvent>
			(oldId, std::vector <int> { 0, 0 })));
	input -> notify (MCHEmul::Event (MCHEmul::InputOSSystem::_JOYSTICKBUTTONRELEASED, 0,
		std::make_shared <MCHEmul::InputOSSystem::JoystickButtonEvent>
			(oldId, 0, false)));
}

// ---
MCHEmul::QtMainWindow::PeripheralConnectionOptions C264::C264MainWindow::peripheralConnectionOptions
	(const MCHEmul::Emulator& emulator, int id) const
{
	PeripheralConnectionOptions result;
	// Both ways of emulating the 1531 occupy the same cassette port.
	if (id == C264::Datasette1531::_ID || id == C264::Datasette1531Injection::_ID)
	{
		result._detail = tr ("Datasette port");
		result._resource = QStringLiteral ("Datasette");
		result._replaceOnCheck = true;

		return (result);
	}

	const int diskSlot = id - C264::Disk1541Simulation::_DEFAULTID,
		printerSlot = id - C264::StandardSerialPrinterSimulation::_DEFAULTID;
	const bool disk = diskSlot >= 0 && diskSlot < 4;
	if (!disk && (printerSlot < 0 || printerSlot >= 2))
		return (result);

	// The catalog ID identifies an instance. The IEC number identifies its address
	// on the serial bus. Inspect the live or cached instance before proposing defaults.
	const MCHEmul::IOPeripheral* peripheral = emulator.computer () -> peripheral (id);
	if (peripheral == nullptr)
		peripheral = emulator.peripherialBuilder () -> existingPeripheral (id);
	const auto* serial = dynamic_cast <const COMMODORE::SerialIOPeripheral*> (peripheral);
	const int number = serial != nullptr
		? serial -> deviceNumber ()
		: (disk ? C264::Disk1541Simulation::_DEFAULTDEVICENUMBER + diskSlot
			: C264::StandardSerialPrinterSimulation::_DEFAULTDEVICENUMBER + printerSlot);
	result._detail = tr ("IEC %1").arg (number);
	result._resource = QStringLiteral ("IEC %1").arg (number);

	if (serial == nullptr)
	{
		// Match each builder's parameter syntax. Give the second new printer an
		// independent output file so it can coexist with the default printer.
		result._attributes ["0"] = disk ? std::to_string (number) : "D:" + std::to_string (number);
		if (!disk && printerSlot != 0)
			result._attributes ["1"] = "F:Printer-5.txt";
	}

	return (result);
}

// ---
MCHEmul::QtMainWindow::PeripheralFileOptions C264::C264MainWindow::peripheralFileOptions
	(const MCHEmul::IOPeripheral& peripheral) const
{
	const auto* disk = dynamic_cast <const C264::Disk1541Simulation*> (&peripheral);
	if (disk != nullptr)
		return (PeripheralFileOptions { tr ("1541 (IEC %1)").arg ((int) disk -> deviceNumber ()),
			{ { QStringLiteral ("*.d64"), typeid (COMMODORE::D64FileData) } },
			{ { QStringLiteral ("*.d64"), typeid (COMMODORE::D64FileData) } } });

	if (dynamic_cast <const C264::Datasette1531*> (&peripheral) != nullptr)
		return (PeripheralFileOptions { tr ("Datasette 1531"),
			{ { QStringLiteral ("*.tap"), typeid (COMMODORE::TAPFileData) } },
			{ { QStringLiteral ("*.tap"), typeid (COMMODORE::TAPFileData) } } });

	if (dynamic_cast <const C264::Datasette1531Injection*> (&peripheral) != nullptr)
		return (PeripheralFileOptions { tr ("Datasette 1531 (Injection)"),
			{ { QStringLiteral ("*.prg"), typeid (COMMODORE::PRGFileData) } },
			{ } });

	if (dynamic_cast <const C264::Cartridge*> (&peripheral) != nullptr)
		return (PeripheralFileOptions { tr ("Cartridge"),
			{ { QStringLiteral ("*.crt"), typeid (COMMODORE::CRTFileData) } },
			{ } });

	if (dynamic_cast <const MCHEmul::Typewriter*> (&peripheral) != nullptr)
		return (PeripheralFileOptions { tr ("Typewriter"),
			{ { QStringLiteral ("*.key"), typeid (MCHEmul::KeystrokeData) } },
			{ { QStringLiteral ("*.key"), typeid (MCHEmul::KeystrokeData) } } });

	return (MCHEmul::QtMainWindow::peripheralFileOptions (peripheral));
}

// ---
std::vector <MCHEmul::QtMainWindow::PrinterInfo> C264::C264MainWindow::connectedPrinters () const
{
	std::vector <PrinterInfo> result;
	const MCHEmul::Computer* machine = computer ();
	if (machine == nullptr)
		return (result);

	for (const auto& peripheral : machine -> peripherals ())
	{
		const auto* printer =
			dynamic_cast <const COMMODORE::SerialPrinterPeripheralSimulation*> (peripheral.second);
		if (printer == nullptr)
			continue;

		const MCHEmul::MatrixPrinterEmulation& emulation = *printer -> emulation ();
		const QString fileName = QString::fromStdString (emulation.printerFileName ());
		result.emplace_back (PrinterInfo { peripheral.first, printer -> deviceNumber (),
			QString::fromStdString (emulation.configuration ()._description),
			fileName.isEmpty () ? QString () : QFileInfo (fileName).absoluteFilePath (),
			emulation.canFinishPage () });
	}

	std::sort (result.begin (), result.end (),
		[] (const PrinterInfo& first, const PrinterInfo& second)
			{ return (first._deviceNumber < second._deviceNumber); });

	return (result);
}

// ---
QCheckBox* C264::C264MainWindow::addGridOption (QFormLayout& form) const
{
	QCheckBox* option = new QCheckBox (tr ("Show Raster Interrupt Line"));
	form.addRow (option);
	return (option);
}

// ---
void C264::C264MainWindow::fillGridColors (QComboBox& colors) const
{
	// Screen::drawAdditional uses TED luminance 5 for every GRIDON color index.
	const std::pair <QString, unsigned int> palette [] =
		{ { tr ("Black"), 0x000000 }, { tr ("White"), 0xaaaaaa },
		  { tr ("Red"), 0xf5aaaa }, { tr ("Cyan"), 0x80d4d3 },
		  { tr ("Purple"), 0xec9af3 }, { tr ("Green"), 0x80e185 },
		  { tr ("Blue"), 0xabafff }, { tr ("Yellow"), 0xc8c83f },
		  { tr ("Orange"), 0xe0ab71 }, { tr ("Brown"), 0xd0b66c },
		  { tr ("Yellow-green"), 0xaad56a }, { tr ("Pink"), 0xf59eba },
		  { tr ("Blue-green"), 0x85d9b4 }, { tr ("Light blue"), 0x99bcff },
		  { tr ("Dark blue"), 0xb6a6ff }, { tr ("Light green"), 0x8acb53 } };

	QPixmap swatch (16, 16);
	for (const auto& color : palette)
	{
		swatch.fill (QColor::fromRgb (color.second));
		colors.addItem (QIcon (swatch), color.first, colors.count ());
	}
}
