#include <VIC20/VIC20Emulator.hpp>
#include <VIC20/VIC20.hpp>
#include <VIC20/Screen.hpp>
#include <VIC20/Cartridge.hpp>
#include <VIC20/StdSerialPrinter.hpp>
#include <VIC20/1541Disk.hpp>

// ---
const unsigned char VIC20::VIC20Emulator::_PARAMNTSC = 'n';
const unsigned char VIC20::VIC20Emulator::_PARAMBORDER = 'b';
const unsigned char VIC20::VIC20Emulator::_PARAMCONFIGURATION = 'w';

// ---
void VIC20::VIC20Emulator::printOutParameters (std::ostream& o) const
{
	MCHEmul::Emulator::printOutParameters (o);

	o << "Commodore VIC20 configuration" << std::endl
	  << "/n              Use NTSC video timing (default PAL)." << std::endl
	  << "/b[COLOR]       Show the grid using palette index 0 to 15." << std::endl
	  << "                An omitted colour or a value above 15 selects black (0)." << std::endl
	  << "/iLANG          Select the character and KERNAL ROMs." << std::endl
	  << "                ENG: English (default). SWE: Swedish. DKA: Danish." << std::endl
	  << "                JAP: Japanese. Without /n, /iJAP selects English." << std::endl
	  << "/wCONF          Select the RAM expansion in KiB." << std::endl
	  << "                0: Unexpanded (default, 5 KiB installed)." << std::endl
	  << "                1: +3    2: +8    3: +16   4: +24   5: +32" << std::endl
	  << "                6: +11 (3 + 8)    7: +19 (3 + 16)" << std::endl
	  << "                8: +27 (3 + 24)   9: +35 (3 + 32)" << std::endl
	  << "                Values above 9 select configuration 9." << std::endl << std::endl;

	o << "Peripheral IDs for /p" << std::endl
	  << "10: Typewriter. 203: VIC20 cartridge (CRT)." << std::endl
	  << "100: 1530 Datasette (TAP). 101: Program injection (PRG)." << std::endl
	  << "Choose either 100 or 101." << std::endl
	  << "205-206: Serial printers. 215-218: 1541 drives (D64)." << std::endl << std::endl;

	o << "Examples" << std::endl
	  << "/w0" << std::endl
	  << "/w1 /p101" << std::endl
	  << "/w3 /p215" << std::endl
	  << "/w9 /b14" << std::endl
	  << "/n /iJAP" << std::endl << std::endl;

	o << "If initialization fails, check the emulator log and BIOS directory." << std::endl;
}

// ---
bool VIC20::VIC20Emulator::initialize ()
{
	if (!MCHEmul::Emulator::initialize ())
		return (false);

	// Draw border, Which color?
	dynamic_cast <VIC20::Screen*> (dynamic_cast <VIC20::CommodoreVIC20*> (computer ()) -> 
		device (VIC20::Screen::_ID)) -> setDrawGrid (drawBorder (), borderColor ());

	return (true);
}

// ---
MCHEmul::Computer* VIC20::VIC20Emulator::createComputer () const
{
	std::string lang = computerLanguage ();

	// When the language is japannesse, the NTSC system must be active...
	if (lang == "JAP" && !NTSCSystem ())
	{
		lang = MCHEmul::_DEFAULTLANGUAGE;

		_LOG (lang + std::string (" requieres NTSC system"));
	}

	return (
		new VIC20::CommodoreVIC20 (
			asciiToCodeConverter (),
			(Memory::Configuration) configurationMode (),
			NTSCSystem () ? VIC20::VisualSystem::_NTSC : VIC20::VisualSystem::_PAL,
			lang, _nativeWindow));
}
