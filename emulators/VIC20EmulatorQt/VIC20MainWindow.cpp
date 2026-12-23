#include "VIC20MainWindow.hpp"
#include <VIC20/1541Disk.hpp>
#include <VIC20/VIC20.hpp>
#include <VIC20/Cartridge.hpp>
#include <VIC20/CommandBuilder.hpp>
#include <VIC20/OSIO.hpp>
#include <VIC20/StdSerialPrinter.hpp>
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
#include <QtCore/QTimer>
#include <QtGui/QKeyEvent>
#include <QtGui/QColor>
#include <QtGui/QIcon>
#include <QtGui/QPixmap>
#include <QActionGroup>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QComboBox>
#include <algorithm>

// ---
VIC20::VIC20MainWindow::VIC20MainWindow ()
	: MCHEmul::QtMainWindow (tr ("Commodore VIC-20"),
		new VIC20::CommandBuilder (new MCHEmul::StandardCommandBuilder),
		QStringLiteral ("VIC20Emulator_UserGuide.docx")),
	  _lightPenAction (nullptr), _expansionMenu (nullptr)
{
	QMenu* menu = addMachineMenu (tr ("VIC20"));
	addQueryAction (*menu, tr ("VIC-I..."), this, &VIC20MainWindow::showVICIStatus);
	addQueryAction (*menu, tr ("VIA 1..."), this, &VIC20MainWindow::showVIA1Status);
	addQueryAction (*menu, tr ("VIA 2..."), this, &VIC20MainWindow::showVIA2Status);
	menu -> addSeparator ();
	addQueryAction (*menu, tr ("Screen Memory..."), this, &VIC20MainWindow::showScreenMemory);
	addQueryAction (*menu, tr ("Color Memory..."), this, &VIC20MainWindow::showColorMemory);
	addQueryAction (*menu, tr ("Draw Characters..."), this, &VIC20MainWindow::showCharacters);
	menu -> addSeparator ();

	_lightPenAction = menu -> addAction (tr ("Light Pen"));
	_lightPenAction -> setCheckable (true);
	connect (_lightPenAction, &QAction::triggered, this, &VIC20MainWindow::toggleLightPen);

	_expansionMenu = menu -> addMenu (tr ("RAM Expansion"));
	QActionGroup* expansions = new QActionGroup (_expansionMenu);
	using Configuration = VIC20::Memory::Configuration;
	const std::pair <Configuration, QString> options [] =
		{ { Configuration::_NOEXPANDED, tr ("Unexpanded") },
		  { Configuration::_3KEXPANSION, tr ("+3 KiB") },
		  { Configuration::_8KEXPANSION, tr ("+8 KiB") },
		  { Configuration::_11KEXPANSION, tr ("+11 KiB") },
		  { Configuration::_16KEXPANSION, tr ("+16 KiB") },
		  { Configuration::_19KEXPANSION, tr ("+19 KiB") },
		  { Configuration::_24KEXPANSION, tr ("+24 KiB") },
		  { Configuration::_27KEXPANSION, tr ("+27 KiB") },
		  { Configuration::_32KEXPANSION, tr ("+32 KiB") },
		  { Configuration::_35KEXPANSION, tr ("+35 KiB") } };
	for (const auto& option : options)
	{
		QAction* action = _expansionMenu -> addAction (option.second);
		action -> setData (static_cast <int> (option.first));
		action -> setCheckable (true);
		expansions -> addAction (action);
	}

	connect (expansions, &QActionGroup::triggered, this, &VIC20MainWindow::changeExpansion);
	connect (menu, &QMenu::aboutToShow, this, &VIC20MainWindow::updateMachineMenu);
	updateMachineMenu ();
}

// ---
void VIC20::VIC20MainWindow::toggleLightPen (bool enabled)
{
	executeMachineCommand (enabled ? "LIGHTPEN ON" : "LIGHTPEN OFF");
	updateMachineMenu ();
}

// ---
void VIC20::VIC20MainWindow::updateMachineMenu ()
{
	const auto* machine = dynamic_cast <const VIC20::CommodoreVIC20*> (computer ());
	const auto* vic = machine == nullptr ? nullptr : machine -> vicI ();
	_lightPenAction -> setEnabled (vic != nullptr);
	_lightPenAction -> setChecked (vic != nullptr && vic -> lightPenActive ());

	// A loaded cartridge supplies its own memory map on every restart.
	const auto* cartridge = machine == nullptr ? nullptr :
		dynamic_cast <const VIC20::Cartridge*> (machine -> peripheral (VIC20::Cartridge::_ID));
	const bool mapped = cartridge != nullptr && !cartridge -> data ()._data.empty ();
	_expansionMenu -> setEnabled (machine != nullptr && !mapped);
	_expansionMenu -> setTitle (mapped ? tr ("RAM Expansion (Cartridge)") : tr ("RAM Expansion"));
	for (QAction* action : _expansionMenu -> actions ())
		action -> setChecked (machine != nullptr &&
			action -> data ().toInt () == static_cast <int> (machine -> configuration ()));
}

// ---
void VIC20::VIC20MainWindow::changeExpansion (QAction* action)
{
	const auto* machine = dynamic_cast <const VIC20::CommodoreVIC20*> (computer ());
	const auto cfg = static_cast <VIC20::Memory::Configuration> (action -> data ().toInt ());
	if (machine == nullptr || machine -> configuration () == cfg)
		return;

	const auto answer = QMessageBox::question (this, tr ("RAM Expansion"),
		tr ("Set RAM expansion to %1 and restart the VIC-20? Unsaved programs will be lost.")
			.arg (action -> text ()), QMessageBox::Yes | QMessageBox::No, QMessageBox::No);

	// The modal dialog can process events. Recheck the attached machine and cartridge.
	updateMachineMenu ();
	if (answer != QMessageBox::Yes || machine != computer () || !_expansionMenu -> isEnabled ())
		return;

	// QtMainWindow exposes a read-only view of the emulator's mutable memory.
	auto* memory = const_cast <VIC20::Memory*> (static_cast <const VIC20::Memory*> (machine -> memory ()));
	memory -> setConfiguration (cfg);
	hardReset ();
	updateMachineMenu ();
}

// ---
bool VIC20::VIC20MainWindow::eventFilter (QObject* object, QEvent* event)
{
	if (object == centralWidget ())
	{
		if (event -> type () == QEvent::FocusOut)
			_keyPressTimes.clear ();

		if (event -> type () == QEvent::KeyPress || event -> type () == QEvent::KeyRelease)
		{
			const auto* key = static_cast <QKeyEvent*> (event);
			const quint32 scan = key -> nativeScanCode ();
			if (!key -> isAutoRepeat () && event -> type () == QEvent::KeyPress)
			{
				const bool handled = MCHEmul::QtMainWindow::eventFilter (object, event);
				if (handled)
					_keyPressTimes [scan].start ();
				return (handled);
			}

			auto press = _keyPressTimes.find (scan);
			if (!key -> isAutoRepeat () && press != _keyPressTimes.end ())
			{
				// InputOSSystem drains the SDL queue at 25 Hz. Keep short taps
				// visible for one poll so the VIA sees the key before its release.
				const int delay = 50 - (int) press -> second.elapsed ();
				_keyPressTimes.erase (press);
				if (delay > 0)
				{
					QTimer::singleShot (delay, this, [this, scan] ()
					{
						if (!centralWidget () -> hasFocus () ||
							_keyPressTimes.find (scan) != _keyPressTimes.end ())
							return;

						QKeyEvent release (QEvent::KeyRelease, Qt::Key_unknown,
							Qt::NoModifier, scan, 0, 0);
						MCHEmul::QtMainWindow::eventFilter (centralWidget (), &release);
					});
					event -> accept ();
					return (true);
				}
			}
		}
	}

	return (MCHEmul::QtMainWindow::eventFilter (object, event));
}

// ---
bool VIC20::VIC20MainWindow::acceptsEmulatedKey (SDL_Scancode key) const
{
	const auto* input = static_cast <const VIC20::InputOSSystem*> (computer () -> inputOSSystem ());

	return (!input -> keystrokesFor (key).empty ());
}

// ---
void VIC20::VIC20MainWindow::joystickAssignmentChanged
	(MCHEmul::Emulator& emulator, int oldId, int)
{
	if (oldId != 0 || emulator.computer () == nullptr)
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
MCHEmul::QtMainWindow::PeripheralConnectionOptions VIC20::VIC20MainWindow::peripheralConnectionOptions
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

	const int diskSlot = id - VIC20::Disk1541Simulation::_DEFAULTID,
		printerSlot = id - VIC20::StandardSerialPrinterSimulation::_DEFAULTID;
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
		: (disk ? VIC20::Disk1541Simulation::_DEFAULTDEVICENUMBER + diskSlot
			: VIC20::StandardSerialPrinterSimulation::_DEFAULTDEVICENUMBER + printerSlot);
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
MCHEmul::QtMainWindow::PeripheralFileOptions VIC20::VIC20MainWindow::peripheralFileOptions
	(const MCHEmul::IOPeripheral& peripheral) const
{
	const auto* disk = dynamic_cast <const VIC20::Disk1541Simulation*> (&peripheral);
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
			{ { QStringLiteral ("*.prg"), typeid (COMMODORE::PRGFileData) } },
			{ } });

	if (dynamic_cast <const VIC20::Cartridge*> (&peripheral) != nullptr)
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
std::vector <MCHEmul::QtMainWindow::PrinterInfo> VIC20::VIC20MainWindow::connectedPrinters () const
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
void VIC20::VIC20MainWindow::fillGridColors (QComboBox& colors) const
{
	// Use the VIC-I palette indices as the values passed to GRIDON.
	const std::pair <QString, unsigned int> palette [] =
		{ { tr ("Black"),          0x000000 }, { tr ("White"),          0xffffff },
		  { tr ("Red"),            0xb61f21 }, { tr ("Cyan"),           0x4df0ff },
		  { tr ("Purple"),         0xb43fff }, { tr ("Green"),          0x44e237 },
		  { tr ("Blue"),           0x1a34ff }, { tr ("Yellow"),         0xdcd71b },
		  { tr ("Orange"),         0xca5400 }, { tr ("Light orange"),   0xe9b072 },
		  { tr ("Light red"),      0xe79293 }, { tr ("Light cyan"),     0x9af7fd },
		  { tr ("Light purple"),   0xe09fff }, { tr ("Light green"),    0x8fe493 },
		  { tr ("Light blue"),     0x8290ff }, { tr ("Light yellow"),   0xe5de85 } };

	QPixmap swatch (16, 16);
	unsigned int index = 0;
	for (const auto& color : palette)
	{
		swatch.fill (QColor::fromRgb (color.second));
		colors.addItem (QIcon (swatch), color.first, index);
		index++;
	}
}
