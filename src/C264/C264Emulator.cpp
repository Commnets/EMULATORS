#include <C264/C264Emulator.hpp>
#include <C264/C264.hpp>
#include <C264/Screen.hpp>
#include <C264/Cartridge.hpp>
#include <C264/1531Datasette.hpp>
#include <C264/StdSerialPrinter.hpp>
#include <C264/1541Disk.hpp>

// ---
const unsigned char C264::C264Emulator::_PARAMNTSC = 'n';
const unsigned char C264::C264Emulator::_PARAMBORDER = 'b';
const unsigned char C264::C264Emulator::_PARAMCONFIGURATION = 'w';
const unsigned char C264::C264Emulator::_PARAMMACHINE = 'm';

// ---
void C264::C264Emulator::printOutParameters (std::ostream& o) const
{
	MCHEmul::Emulator::printOutParameters (o);

	o << "Commodore C264 configuration" << std::endl
	  << "/mMACHINE       Select the computer model." << std::endl
	  << "                C16: Commodore 16 (default)." << std::endl
	  << "                C116: Commodore 116." << std::endl
	  << "                CP4: Commodore Plus/4." << std::endl
	  << "                C16 and C116 share the same implementation." << std::endl
	  << "                Unknown model names select C16." << std::endl
	  << "/wCONF          Select the RAM configuration for C16 and C116." << std::endl
	  << "                0: 16 KiB (default). 1: 32 KiB. 2 or higher: 64 KiB." << std::endl
	  << "                Plus/4 always uses 64 KiB and internal 3+1 ROMs." << std::endl
	  << "                Plus/4 ignores /w." << std::endl
	  << "/n              Use NTSC video timing (default PAL)." << std::endl
	  << "/iLANG          Select the KERNAL ROM." << std::endl
	  << "                ENG: English (default). FRA: French." << std::endl
	  << "                SWE: Swedish. HUN: Hungarian." << std::endl
	  << "/b[COLOR]       Show the grid using TED colour 0 to 15 at luminance 5." << std::endl
	  << "                An omitted colour or a value above 15 selects black (0)." << std::endl << std::endl;

	o << "Peripheral IDs for /p" << std::endl
	  << "10: Typewriter. 203: Cartridge (memory mapping incomplete)." << std::endl
	  << "100: 1531 Datasette (TAP). 101: Program injection (PRG)." << std::endl
	  << "Choose either 100 or 101." << std::endl
	  << "205-206: Serial printers. 215-218: 1541 drives (D64)." << std::endl << std::endl;

	o << "Examples" << std::endl
	  << "/mC16 /w0" << std::endl
	  << "/mC16 /w2 /p101" << std::endl
	  << "/mC116 /w1" << std::endl
	  << "/mCP4" << std::endl
	  << "/mCP4 /p215" << std::endl
	  << "/mCP4 /n /b14" << std::endl << std::endl;

	o << "If initialization fails, check the emulator log and BIOS directory." << std::endl;
}

// ---
bool C264::C264Emulator::initialize ()
{
	if (!MCHEmul::Emulator::initialize ())
		return (false);

	// Draw border, Which color?
	dynamic_cast <C264::Screen*> (dynamic_cast <C264::Commodore264*> (computer ()) -> 
		device (C264::Screen::_ID)) -> setDrawGrid (drawBorder (), borderColor ());

	return (true);
}

// ---
MCHEmul::Computer* C264::C264Emulator::createComputer () const
{ 
	MCHEmul::Computer* result = nullptr;

	// This emulation is able to replicate three types of computers!
	switch (emulattedComputer ())
	{
		case C264::Type::_CPLUS4:
			result = new C264::CommodorePlus4 (
				asciiToCodeConverter (),
				NTSCSystem () 
					? C264::Commodore264::VisualSystem::_NTSC 
					: C264::Commodore264::VisualSystem::_PAL,
				configurationMode (),
				computerLanguage (), _nativeWindow);
			break;

		case C264::Type::_C16:
		case C264::Type::_C116:
		default:
			result = new C264::Commodore16_116 (
				asciiToCodeConverter (),
				NTSCSystem () 
					? C264::Commodore264::VisualSystem::_NTSC 
					: C264::Commodore264::VisualSystem::_PAL,
				configurationMode (),
				computerLanguage (), _nativeWindow);
			break;
	}

	return (result);
}
