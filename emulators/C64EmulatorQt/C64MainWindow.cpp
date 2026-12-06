#include "C64MainWindow.hpp"
#include <C64/1541Disk.hpp>
#include <C64/CommandBuilder.hpp>
#include <C64/OSIO.hpp>
#include <C64/StdSerialPrinter.hpp>
#include <COMMODORE/1530Datasette.hpp>
#include <COMMODORE/SerialIOPeripherals.hpp>
#include <CORE/Computer.hpp>
#include <CORE/IOPBuilder.hpp>
#include <CORE/StdCommandBld.hpp>
#include <EMULATORS/Emulator.hpp>

// ---
// The C64 builder chains to the Commodore and standard builders, just like
// the local console. The base window uses this chain for inspectors and HELP.
C64::C64MainWindow::C64MainWindow ()
	: MCHEmul::QtMainWindow (tr ("Commodore 64"),
		new C64::CommandBuilder (new MCHEmul::StandardCommandBuilder),
		QStringLiteral ("C64Emulator_UserGuide.docx"))
{
	addPendingAction (inputMenu (), tr ("Paddles..."), this, &C64MainWindow::configurePaddles);
	addPendingAction (inputMenu (), tr ("Light Pen..."), this, &C64MainWindow::configureLightPen);
	addPendingAction (audioMenu (), tr ("SID Backend..."), this, &C64MainWindow::selectSIDBackend);

	// Keep machine diagnostics together while using the base window's query lifecycle.
	QMenu* c64 = addMachineMenu (tr ("C64"));
	addQueryAction (*c64, tr ("VIC-II..."), this, &C64MainWindow::showVICIIStatus);
	addPendingAction (*c64, tr ("VIC-II Events..."), this, &C64MainWindow::showVICIIEvents);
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
	addPendingAction (*c64, tr ("Raster Interrupt Positions..."), this, &C64MainWindow::configureRasterInterruptPositions);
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

//-----
// ---
void C64::C64MainWindow::showVICIIStatus ()
{
	showCommandResult (tr ("VIC-II"), "VICII");
}

// ---
void C64::C64MainWindow::showCIA1Status ()
{
	showCommandResult (tr ("CIA 1"), "CIA1");
}

// ---
void C64::C64MainWindow::showCIA2Status ()
{
	showCommandResult (tr ("CIA 2"), "CIA2");
}

// ---
void C64::C64MainWindow::showPLAStatus ()
{
	showCommandResult (tr ("PLA"), "PLA");
}

// ---
void C64::C64MainWindow::showSIDStatus ()
{
	showCommandResult (tr ("SID"), "SID");
}

// ---
// Video commands obtain their snapshots from the VIC-II. The command layer
// selects the appropriate memory view and the shared inspector formats the result.
void C64::C64MainWindow::showScreenMemory ()
{
	showCommandResult (tr ("Screen Memory"), "SCREENDUMP");
}

// ---
void C64::C64MainWindow::showColorMemory ()
{
	showCommandResult (tr ("Color Memory"), "COLORDUMP");
}

// ---
void C64::C64MainWindow::showBitmapMemory ()
{
	showCommandResult (tr ("Bitmap Memory"), "BITMAPDUMP");
}

// ---
void C64::C64MainWindow::showSpritesMemory ()
{
	showCommandResult (tr ("Sprite Memory"), "SPRITESDUMP");
}

// ---
void C64::C64MainWindow::showSprites ()
{
	showCommandResult (tr ("Draw Sprites"), "SPRITESDRAW");
}

// ---
void C64::C64MainWindow::showCharacters ()
{
	showCommandResult (tr ("Draw Characters"), "CHARSDRAW");
}
//-----
