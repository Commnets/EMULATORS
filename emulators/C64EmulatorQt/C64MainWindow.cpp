#include "C64MainWindow.hpp"
#include <C64/1541Disk.hpp>
#include <C64/C64.hpp>
#include <C64/Cartridge.hpp>
#include <C64/CommandBuilder.hpp>
#include <C64/OSIO.hpp>
#include <C64/StdSerialPrinter.hpp>
#include <COMMODORE/1530Datasette.hpp>
#include <COMMODORE/Computer.hpp>
#include <COMMODORE/FileIO.hpp>
#include <COMMODORE/SerialIOPeripherals.hpp>
#include <COMMODORE/SerialPrinters.hpp>
#include <CORE/Computer.hpp>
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
// The C64 builder chains to the Commodore and standard builders, just like
// the local console. The base window uses this chain for inspectors and HELP.
C64::C64MainWindow::C64MainWindow ()
	: MCHEmul::QtMainWindow (tr ("Commodore 64"),
		new C64::CommandBuilder (new MCHEmul::StandardCommandBuilder),
		QStringLiteral ("C64Emulator_UserGuide.docx")),
	  _vicIIEventsAction (nullptr),
	  _paddleActions { nullptr, nullptr },
	  _lightPenAction (nullptr)
{
	// Keep machine diagnostics together while using the base window's query lifecycle.
	QMenu* c64 = addMachineMenu (tr ("C64"));
	addQueryAction (*c64, tr ("VIC-II..."), this, &C64MainWindow::showVICIIStatus);
	_vicIIEventsAction = c64 -> addAction (tr ("VIC-II Events"));
	_vicIIEventsAction -> setCheckable (true);
	_vicIIEventsAction -> setEnabled (false);
	connect (_vicIIEventsAction, &QAction::triggered,
		this, &C64MainWindow::toggleVICIIEvents);
	connect (c64, &QMenu::aboutToShow,
		this, &C64MainWindow::updateVICIIEventsAction);
	addQueryAction (*c64, tr ("CIA 1..."), this, &C64MainWindow::showCIA1Status);
	addQueryAction (*c64, tr ("CIA 2..."), this, &C64MainWindow::showCIA2Status);
	addQueryAction (*c64, tr ("PLA..."), this, &C64MainWindow::showPLAStatus);
	addQueryAction (*c64, tr ("SID..."), this, &C64MainWindow::showSIDStatus);
	c64 -> addSeparator ();
	addQueryAction (*c64, tr ("Screen Memory..."), this, &C64MainWindow::showScreenMemory);
	addQueryAction (*c64, tr ("Color Memory..."), this, &C64MainWindow::showColorMemory);
	addQueryAction (*c64, tr ("Bitmap Memory..."), this, &C64MainWindow::showBitmapMemory);
	addQueryAction (*c64, tr ("Sprite Memory..."), this, &C64MainWindow::showSpritesMemory);
	addQueryAction (*c64, tr ("Draw Sprites..."), this, &C64MainWindow::showSprites);
	addQueryAction (*c64, tr ("Draw Characters..."), this, &C64MainWindow::showCharacters);
	c64 -> addSeparator ();

	QMenu* paddles = c64 -> addMenu (tr ("Paddles"));
	for (unsigned char port = 0; port < 2; port++)
	{
		_paddleActions [port] = paddles -> addAction (tr ("Control Port %1").arg (port + 1));
		_paddleActions [port] -> setCheckable (true);
		connect (_paddleActions [port], &QAction::triggered, this,
			[this, port] (bool enabled) { togglePaddle (port, enabled); });
	}

	_lightPenAction = c64 -> addAction (tr ("Light Pen"));
	_lightPenAction -> setCheckable (true);
	connect (_lightPenAction, &QAction::triggered, this, &C64MainWindow::toggleLightPen);

	connect (c64, &QMenu::aboutToShow, this, &C64MainWindow::updateControllerActions);
	updateControllerActions ();
}

// ---
void C64::C64MainWindow::togglePaddle (unsigned char port, bool enabled)
{
	executeMachineCommand (std::string (enabled ? "PADDLE ON " : "PADDLE OFF ") +
		std::to_string (port));
	updateControllerActions ();
}

// ---
void C64::C64MainWindow::toggleLightPen (bool enabled)
{
	executeMachineCommand (enabled ? "LIGHTPEN ON" : "LIGHTPEN OFF");
	updateControllerActions ();
}

// ---
void C64::C64MainWindow::updateControllerActions ()
{
	const auto* machine = dynamic_cast <const C64::Commodore64*> (computer ());
	const C64::CIA1* cia1 = (machine == nullptr) ? nullptr : machine -> cia1 ();
	const COMMODORE::VICII* vicII = (machine == nullptr) ? nullptr : machine -> vicII ();

	for (unsigned char port = 0; port < 2; port++)
	{
		_paddleActions [port] -> setEnabled (cia1 != nullptr);
		_paddleActions [port] -> setChecked (cia1 != nullptr && cia1 -> isPaddleConnectedAtPort (port));
	}

	_lightPenAction -> setEnabled (vicII != nullptr);
	_lightPenAction -> setChecked (vicII != nullptr && vicII -> lightPenActive ());
}

// ---
void C64::C64MainWindow::toggleVICIIEvents (bool enabled)
{
	executeMachineCommand (enabled ? "VICIIEVENTS ON" : "VICIIEVENTS OFF");
	updateVICIIEventsAction ();
}

// ---
void C64::C64MainWindow::updateVICIIEventsAction ()
{
	const auto* machine = dynamic_cast <const COMMODORE::Computer*> (computer ());
	const COMMODORE::VICII* vicII = (machine == nullptr) ? nullptr : machine -> vicII ();

	_vicIIEventsAction -> setEnabled (vicII != nullptr);
	_vicIIEventsAction -> setChecked (vicII != nullptr && vicII -> drawOtherEvents ());
}

// ---
bool C64::C64MainWindow::acceptsEmulatedKey (SDL_Scancode key) const
{
	const auto* input = static_cast <const C64::InputOSSystem*> (computer () -> inputOSSystem ());

	// RESTORE reaches the machine separately from the ordinary keyboard matrix.
	return (key == C64::InputOSSystem::_RESTOREKEY || !input -> keystrokesFor (key).empty ());
}

// ---
MCHEmul::QtMainWindow::PeripheralConnectionOptions C64::C64MainWindow::peripheralConnectionOptions
	(const MCHEmul::Emulator& emulator, int id) const
{
	PeripheralConnectionOptions result;
	// Both ways of emulating the 1530 occupy the same cassette port.
	if (id == COMMODORE::Datasette1530::_ID || id == COMMODORE::Datasette1530Injection::_ID)
	{
		result._detail = tr ("Datasette port");
		result._resource = QStringLiteral ("Datasette");
		result._replaceOnCheck = true;

		return (result);
	}

	const int diskSlot = id - C64::Disk1541Simulation::_DEFAULTID,
		printerSlot = id - C64::StandardSerialPrinterSimulation::_DEFAULTID;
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
		: (disk ? C64::Disk1541Simulation::_DEFAULTDEVICENUMBER + diskSlot
			: C64::StandardSerialPrinterSimulation::_DEFAULTDEVICENUMBER + printerSlot);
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
MCHEmul::QtMainWindow::PeripheralFileOptions C64::C64MainWindow::peripheralFileOptions
	(const MCHEmul::IOPeripheral& peripheral) const
{
	const auto* disk = dynamic_cast <const C64::Disk1541Simulation*> (&peripheral);
	if (disk != nullptr)
		return (PeripheralFileOptions { tr ("1541 (IEC %1)").arg ((int) disk -> deviceNumber ()),
			{ { QStringLiteral ("*.d64"), typeid (COMMODORE::D64FileData) } },
			{ { QStringLiteral ("*.d64"), typeid (COMMODORE::D64FileData) } } });

	if (dynamic_cast <const COMMODORE::Datasette1530*> (&peripheral) != nullptr)
		return (PeripheralFileOptions { tr ("Datasette 1530"),
			{ { QStringLiteral ("*.tap"), typeid (COMMODORE::TAPFileData) } },
			{ { QStringLiteral ("*.tap"), typeid (COMMODORE::TAPFileData) } } });

	if (dynamic_cast <const COMMODORE::Datasette1530Injection*> (&peripheral) != nullptr)
		return (PeripheralFileOptions { tr ("Datasette 1530 (Injection)"),
			{ { QStringLiteral ("*.t64"), typeid (COMMODORE::T64FileData) },
			  { QStringLiteral ("*.prg"), typeid (COMMODORE::PRGFileData) } },
			{ } });

	if (dynamic_cast <const C64::Cartridge*> (&peripheral) != nullptr)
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
std::vector <MCHEmul::QtMainWindow::PrinterInfo> C64::C64MainWindow::connectedPrinters () const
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
		result.emplace_back (PrinterInfo { peripheral.first, (int) (printer -> deviceNumber ()),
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
void C64::C64MainWindow::fillGridColors (QComboBox& colors) const
{
	// Use the VIC-II palette indices as the values passed to GRIDON.
	const std::pair <QString, unsigned int> palette [] =
		{ { tr ("Black"),       0x000000 }, { tr ("White"),       0xffffff },
		  { tr ("Red"),         0x924a40 }, { tr ("Cyan"),        0x84c5cc },
		  { tr ("Violet"),      0x9351b6 }, { tr ("Green"),       0x72b14b },
		  { tr ("Blue"),        0x483aaa }, { tr ("Yellow"),      0xd5df7c },
		  { tr ("Orange"),      0x99692d }, { tr ("Brown"),       0x675200 },
		  { tr ("Light Red"),   0xc18178 }, { tr ("Dark Gray"),   0x606060 },
		  { tr ("Medium Gray"), 0x8a8a8a }, { tr ("Light Green"), 0xb3ec91 },
		  { tr ("Light Blue"),  0x867ade }, { tr ("Light Gray"),  0xb3b3b3 } };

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
QCheckBox* C64::C64MainWindow::addGridOption (QFormLayout& form) const
{
	QCheckBox* option = new QCheckBox (tr ("Show Sprite Borders and Raster Interrupt Positions"));
	form.addRow (option);

	return (option);
}
