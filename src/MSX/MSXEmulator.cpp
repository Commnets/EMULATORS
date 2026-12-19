#include <MSX/MSXEmulator.hpp>
#include <MSX/MSX.hpp>
#include <MSX/Screen.hpp>

// ---
const unsigned char MSX::MSXEmulator::_PARAMNTSC = 'n';
const unsigned char MSX::MSXEmulator::_PARAMBORDER = 'b';
const unsigned char MSX::MSXEmulator::_PARAMCONFIGURATION = 'w';
const unsigned char MSX::MSXEmulator::_PARAMMACHINE = 'm';

// ---
MSX::MSXEmulator::~MSXEmulator ()
{ 
	// The model belongs to the emulator!
	delete (_model);
}

// ---
void MSX::MSXEmulator::printOutParameters (std::ostream& o) const
{
	MCHEmul::Emulator::printOutParameters (o);

	o << "MSX configuration" << std::endl
	  << "/mMACHINE       Select the computer model at startup." << std::endl
	  << "                Omit /m to select the Standard model." << std::endl
	  << "                Unknown model names also select Standard." << std::endl
	  << "/wCONF          Select the memory configuration (default 0)." << std::endl
	  << "                Unsupported configurations use the factory memory layout." << std::endl
	  << "/iLANG          Select the BIOS language (default ENG)." << std::endl
	  << "/n              Use NTSC video timing where supported (default PAL)." << std::endl
	  << "/b[COLOR]       Show the grid at startup." << std::endl
	  << "                0: Transparent. 1: Black. 2: Medium green. 3: Light green." << std::endl
	  << "                An omitted colour selects 0. Values above 3 select 3." << std::endl
	  << "                GRIDON supports palette indices 0 to 15 during execution." << std::endl << std::endl;

	o << "Available MSX1 models" << std::endl
	  << "Standard: 16 KiB RAM, English BIOS, PAL only." << std::endl
	  << "SVI728: Spectravideo SVI-728 (ENG or ESP)." << std::endl
	  << "  /w0: 64 KiB of internal RAM." << std::endl
	  << "  /w1: 64 KiB of internal RAM plus a 64 KiB SVI-747 cartridge." << std::endl
	  << "       128 KiB installed, accessed through the MSX slot system." << std::endl
	  << "SONYHB10P: Sony HB-10P, 16 KiB RAM, ENG." << std::endl
	  << "PHILIPSVG8010: Philips VG-8010, 32 KiB RAM, ENG or FRA." << std::endl
	  << "CANONV20: Canon V-20, 64 KiB RAM, ENG." << std::endl
	  << "Use /w0 for models without an expansion configuration." << std::endl << std::endl;

	o << "Unsupported model" << std::endl
	  << "SVI738: Spectravideo SVI-738 (MSX2), not implemented yet." << std::endl << std::endl;

	o << "Peripheral IDs for /p" << std::endl
	  << "10: Typewriter (KEY)." << std::endl
	  << "101: Datasette with program injection (CAS)." << std::endl << std::endl;

	o << "Examples" << std::endl
	  << "/mSVI728 /w0 /iESP" << std::endl
	  << "/mSVI728 /w1 /p101" << std::endl
	  << "/mCANONV20 /w0 /p101" << std::endl
	  << "/mPHILIPSVG8010 /iFRA" << std::endl
	  << "/mSONYHB10P /b3" << std::endl << std::endl;

	o << "If initialization fails, check the emulator log and BIOS directory." << std::endl;
}

// ---
bool MSX::MSXEmulator::initialize ()
{
	if (!MCHEmul::Emulator::initialize ())
		return (false);

	// Draw border, Which color?
	dynamic_cast <MSX::Screen*> (dynamic_cast <MSX::MSXComputer*> (computer ()) -> 
		device (MSX::Screen::_ID)) -> setDrawGrid (drawBorder (), borderColor ());

	return (true);
}

// ---
MSX::MSXModel* MSX::MSXEmulator::createModel () const
{
	MSX::MSXModel* result = nullptr;
	if (cmdlineArguments ().existsArgument (_PARAMMACHINE))
	{
		std::string mT = 
			MCHEmul::upper (cmdlineArguments ().argumentAsString (_PARAMMACHINE));
		if (mT == "SVI728")	result = new MSX::SVI728 (NTSCSystem () 
			? MSX::MSXModel::VisualSystem::_NTSC : MSX::MSXModel::VisualSystem::_PAL);
		else if (mT == "SONYHB10P") result = new MSX::SonyHB10P (NTSCSystem ()
			? MSX::MSXModel::VisualSystem::_NTSC : MSX::MSXModel::VisualSystem::_PAL);
		else if (mT == "PHILIPSVG8010") result = new MSX::PhilipsVG8010 (NTSCSystem ()
			? MSX::MSXModel::VisualSystem::_NTSC : MSX::MSXModel::VisualSystem::_PAL);
		else if (mT == "CANONV20") result = new MSX::CanonV20 (NTSCSystem ()
			? MSX::MSXModel::VisualSystem::_NTSC : MSX::MSXModel::VisualSystem::_PAL);
		else if (mT == "SVI738") result = new MSX::SVI738 (NTSCSystem () 
			? MSX::MSXModel::VisualSystem::_NTSC : MSX::MSXModel::VisualSystem::_PAL);
		else
		{
			result = new MSX::MSXStdModel;

			_LOG ("Unknown machine type:" + mT); // But the standard one is assigned, 
												 // althought it is not correct!
		}
	}
	else
		result = new MSX::MSXStdModel; // Default model

	return (result);
}
