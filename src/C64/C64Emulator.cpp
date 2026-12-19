#include <C64/C64Emulator.hpp>
#include <C64/C64.hpp>
#include <C64/Cartridge.hpp>
#include <C64/1541Disk.hpp>
#include <C64/StdSerialPrinter.hpp>

// ---
const unsigned char C64::C64Emulator::_PARAMNTSC = 'n';
const unsigned char C64::C64Emulator::_PARAMSID = 'w';
const unsigned char C64::C64Emulator::_PARAMBORDER = 'b';

// ---
C64::C64Emulator::C64Emulator (const MCHEmul::CommandLineArguments& args,
		MCHEmul::CommunicationSystem* cS, void* nativeWindow)
	: COMMODORE::Emulator (args, cS),
	  _nativeWindow (nativeWindow)
{
	// Nothing else.
}

// ---
void C64::C64Emulator::printOutParameters (std::ostream& o) const
{
	MCHEmul::Emulator::printOutParameters (o);

	o << "Commodore 64 configuration" << std::endl
	  << "/n              Use NTSC video timing (default PAL)." << std::endl
	  << "/b[COLOR]       Show the grid using palette index 0 to 15." << std::endl
	  << "                An omitted colour or a value above 15 selects black (0)." << std::endl
	  << "/wTYPE          Select the SID emulation library." << std::endl
	  << "                OWN: ICF (default). SID: reSID." << std::endl
	  << "                Other values select OWN." << std::endl
	  << "/iLANG          Select the ROM set." << std::endl
	  << "                ENG: English (default). ESP: Spanish. JAP: Japanese." << std::endl
	  << "                SWE: Swedish. DKA: Danish." << std::endl << std::endl;

	o << "Peripheral IDs for /p" << std::endl
	  << "10: Typewriter. 203: Cartridge (CRT)." << std::endl
	  << "100: Datasette (TAP). 101: Program injection (T64 or PRG)." << std::endl
	  << "Choose either 100 or 101." << std::endl
	  << "205-206: Serial printers. 215-218: 1541 drives (D64)." << std::endl << std::endl;

	o << "Examples" << std::endl
	  << "/iESP" << std::endl
	  << "/n /wSID /b14" << std::endl
	  << "/p101" << std::endl
	  << "/p10,215" << std::endl << std::endl;

	o << "If initialization fails, check the emulator log and BIOS directory." << std::endl;
}

// ---
bool C64::C64Emulator::initialize ()
{
	if (!MCHEmul::Emulator::initialize ())
		return (false);

	// Draw border, Which color?
	dynamic_cast <C64::Screen*> (dynamic_cast <C64::Commodore64*> (computer ()) -> 
		device (C64::Screen::_ID)) -> setDrawGrid (drawBorder (), borderColor ());

	return (true);
}
