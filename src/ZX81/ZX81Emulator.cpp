#include <ZX81/ZX81Emulator.hpp>
#include <ZX81/ZX81.hpp>
#include <ZX81/Screen.hpp>
#include <ZX81/Cartridge.hpp>
#include <ZX81/Datasette.hpp>

// ---
const unsigned char ZX81::ZX81Emulator::_PARAMNTSC = 'n';
const unsigned char ZX81::ZX81Emulator::_PARAMBORDER = 'b';
const unsigned char ZX81::ZX81Emulator::_PARAMCONFIGURATION = 'w';
const unsigned char ZX81::ZX81Emulator::_PARAMMACHINE = 'm';

// ---
void ZX81::ZX81Emulator::printOutParameters (std::ostream& o) const
{
	MCHEmul::Emulator::printOutParameters (o);

	o << "Sinclair ZX80 and ZX81 configuration" << std::endl
	  << "/mMACHINE       Select the computer model and ROM version." << std::endl
	  << "                ZX80: 4 KiB ROM (default)." << std::endl
	  << "                ZX811: ZX81 with ROM version 1." << std::endl
	  << "                ZX812: ZX81 with ROM version 2." << std::endl
	  << "                ZX813: ZX81 with ROM version 3." << std::endl
	  << "                ZX81 models use an 8 KiB ROM." << std::endl
	  << "                Unknown model names select ZX80." << std::endl
	  << "/wCONF          Select the RAM configuration." << std::endl
	  << "                ZX80 always uses 1 KiB and ignores expansion requests." << std::endl
	  << "                ZX81 configurations:" << std::endl
	  << "                0: 1 KiB (default)." << std::endl
	  << "                1: 16 KiB." << std::endl
	  << "                2: 16 KiB with WRX refresh reads." << std::endl
	  << "                Unknown configurations select 0." << std::endl
	  << "/iENG           English only. Select the ROM version with /m." << std::endl
	  << "/r[YES|NO]      Has no effect. ZX80 and ZX81 have no sound device." << std::endl
	  << "/n              Both machines use PAL." << std::endl
	  << "                An NTSC request writes a warning to the log." << std::endl
	  << "/b[COLOR]       Show the grid using palette index 0 to 15." << std::endl
	  << "                An omitted colour selects black (0)." << std::endl
	  << "                Values above 15 select 15." << std::endl << std::endl;

	o << "Peripheral IDs for /p" << std::endl
	  << "10: Typewriter." << std::endl
	  << "100: Datasette with pulse playback and recording (.tzx)." << std::endl
	  << "101: Program injection." << std::endl
	  << "     ZX80: .o or .80 files." << std::endl
	  << "     ZX81: .p, .81 or .p81 files." << std::endl
	  << "102: ZX Printer (ZX81 only)." << std::endl
	  << "201: Cartridge. The peripheral builder recognizes this ID," << std::endl
	  << "     but POSSIBLEPERS does not list it." << std::endl
	  << "Choose either 100 or 101." << std::endl << std::endl;

	o << "Examples" << std::endl
	  << "/mZX80" << std::endl
	  << "/mZX813 /w1 /p101" << std::endl
	  << "/mZX813 /w2" << std::endl
	  << "/mZX813 /b14" << std::endl
	  << "/mZX813 /w1 /p10,102" << std::endl << std::endl;

	o << "If initialization fails, check the emulator log and BIOS directory." << std::endl;
}

// ---
ZX81::Type ZX81::ZX81Emulator::emulatedComputer () const
{ 
	// The default type...
	ZX81::Type result = Type::_ZX80;

	if (cmdlineArguments ().existsArgument (_PARAMMACHINE))
	{
		std::string mT = 
			MCHEmul::upper (cmdlineArguments ().argumentAsString (_PARAMMACHINE));

		if (mT == "ZX80") result = ZX81::Type::_ZX80;
		else if (mT == "ZX811") result = ZX81::Type::_ZX811;
		else if (mT == "ZX812") result = ZX81::Type::_ZX812;
		else if (mT == "ZX813") result = ZX81::Type::_ZX813;
		else
			_LOG ("Type of computer " + mT + " not vailable. ZX80 taken as default");
	}

	return (result);
}

// ---
bool ZX81::ZX81Emulator::initialize ()
{
	if (!MCHEmul::Emulator::initialize ())
		return (false);

	// Draw border, Which color?
	dynamic_cast <ZX81::Screen*> (dynamic_cast <ZX81::SinclairZX81*> (computer ()) -> 
		device (ZX81::Screen::_ID)) -> setDrawGrid (drawBorder (), borderColor ());

	return (true);
}

// ----
MCHEmul::Computer* ZX81::ZX81Emulator::createComputer () const
{ 
	MCHEmul::Computer* result = nullptr;

	// By default it will be a ZX80
	// @see emulattedCompuer method!
	ZX81::Type t = emulatedComputer ();

	// Depending on the type of computer 
	// the possibilities allowed will be ones or others!
	switch (t)
	{
		case ZX81::Type::_ZX80:
			{
				result = new ZX81::SinclairZX81 (
					asciiToCodeConverter (),
					ZX81::Memory::Configuration::_NOEXPANDED /** No expansion admitted. */,
					ZX81::SinclairZX81::VisualSystem::_PAL /** PAL is always mandatory in this emulation. */,
					ZX81::Type::_ZX80, _nativeWindow);

				if (NTSCSystem ())
					_LOG ("ZX80 emulation is ready only for PAL systems");
				if (configurationMode () != (unsigned int) ZX81::Memory::Configuration::_NOEXPANDED)
					_LOG ("ZX80 emulation is ready only under _NOTEXPANDED configuration");
			}

			break;

		case ZX81::Type::_ZX811:
		case ZX81::Type::_ZX812:
		case ZX81::Type::_ZX813:
			{
				unsigned int cM = configurationMode ();
				if (cM != 0 && cM != 1 && cM != 2)
				{
					cM = 0;

					_LOG ("ZX81 configuration mode " + std::to_string (cM) + 
						" not allowed. _NOTEXPANDED taken as default");
				}
				
				result = new ZX81::SinclairZX81 (
					asciiToCodeConverter (),
					(ZX81::Memory::Configuration) cM,
					ZX81::SinclairZX81::VisualSystem::_PAL /** PAL is always mandatory in this emulation. */,
					t, _nativeWindow);

				if (NTSCSystem ())
					_LOG ("ZX81 (any type) emulation is ready only for PAL systems");
			}

			break;

		// It shouldn't happen (emulattedComputer function controls this), but just in case...
		default:
			{
				_LOG ("ZX81 type of computer " + 
					std::to_string ((int) t) + " not supported");

				assert (false);
			}

			break;
	}

	return (result);
}
