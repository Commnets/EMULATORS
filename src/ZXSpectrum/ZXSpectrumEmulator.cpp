#include <ZXSpectrum/ZXSpectrumEmulator.hpp>
#include <ZXSpectrum/ZXSpectrum.hpp>
#include <ZXSpectrum/Screen.hpp>
#include <ZXSpectrum/Cartridge.hpp>
#include <ZXSpectrum/Datasette.hpp>

// ---
const unsigned char ZXSPECTRUM::ZXSpectrumEmulator::_PARAMNTSC = 'n';
const unsigned char ZXSPECTRUM::ZXSpectrumEmulator::_PARAMBORDER = 'b';
const unsigned char ZXSPECTRUM::ZXSpectrumEmulator::_PARAMCONFIGURATION = 'w';
const unsigned char ZXSPECTRUM::ZXSpectrumEmulator::_PARAMMACHINE = 'm';

// ---
void ZXSPECTRUM::ZXSpectrumEmulator::printOutParameters (std::ostream& o) const
{
	MCHEmul::Emulator::printOutParameters (o);

	o << "Sinclair ZX Spectrum configuration" << std::endl
	  << "/mMACHINE       Select the computer model." << std::endl
	  << "                ZXSTD: Standard ZX Spectrum (default)." << std::endl
	  << "                Unknown model names select ZXSTD." << std::endl
	  << "/wCONF          Select the installed RAM." << std::endl
	  << "                0: 16 KiB (default)." << std::endl
	  << "                1: 48 KiB." << std::endl
	  << "                Values above 1 select 48 KiB." << std::endl
	  << "/iLANG          Select the BASIC ROM." << std::endl
	  << "                ENG: English (default). ESP: Spanish." << std::endl
	  << "                NOR: Nordic. ARA: Arabic." << std::endl
	  << "/n              Use NTSC video timing (default PAL)." << std::endl
	  << "/b[COLOR]       Show the grid using palette index 0 to 15." << std::endl
	  << "                An omitted colour selects 0." << std::endl
	  << "                Values above 15 select 15." << std::endl << std::endl;

	o << "Peripheral IDs for /p" << std::endl
	  << "10: Typewriter." << std::endl
	  << "100: Datasette with pulse playback (TZX)." << std::endl
	  << "101: Program injection (TAP or TAP-compatible TZX blocks)." << std::endl
	  << "102: ZX Printer." << std::endl
	  << "201: Cartridge. The peripheral builder recognizes this ID," << std::endl
	  << "     but POSSIBLEPERS does not list it." << std::endl
	  << "Choose either 100 or 101." << std::endl << std::endl;

	o << "Examples" << std::endl
	  << "/mZXSTD /w0" << std::endl
	  << "/w1 /iESP" << std::endl
	  << "/w1 /p101" << std::endl
	  << "/w1 /n /b14" << std::endl
	  << "/w1 /p10,102" << std::endl << std::endl;

	o << "Use /w1 for software requiring 48 KiB of RAM." << std::endl << std::endl;

	o << "If initialization fails, check the emulator log and BIOS directory." << std::endl;
}

// ---
bool ZXSPECTRUM::ZXSpectrumEmulator::initialize ()
{
	if (!MCHEmul::Emulator::initialize ())
		return (false);

	// Draw border, Which color?
	dynamic_cast <ZXSPECTRUM::Screen*> (dynamic_cast <ZXSPECTRUM::SinclairZXSpectrum*> (computer ()) -> 
		device (ZXSPECTRUM::Screen::_ID)) -> setDrawGrid (drawBorder (), borderColor ());

	return (true);
}
