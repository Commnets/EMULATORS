#include "stdafx.h"

#include <ZXSpectrum/incs.hpp>

#ifndef _CONSOLE
#include <CORE/SDL.hpp>

#if MCHEMUL_SDL_VERSION == 2
#ifdef __cplusplus
#define C_LINKAGE "C"
#else
#define C_LINKAGE
#endif /* __cplusplus */

#if _MSC_VER >= 1900
extern C_LINKAGE FILE __iob_func[3] = { *stdin,*stdout,*stderr };
#endif

extern C_LINKAGE int main (int argc, char* argv[])
#elif MCHEMUL_SDL_VERSION == 3
// SDL3 supplies the Windows entry point from this header.
#include <SDL3/SDL_main.h>

int main (int argc, char* argv[])
#endif

#else
int _tmain (int argc, _TCHAR* argv[])
#endif /* _CONSOLE */
{
	// Log to a file...
	MCHEmul::LogSystem::_LOGSYSTEM -> addLogChannel 
		(new MCHEmul::LogFileChannel (0, "./ZXSpectrumE.log", 10000 /** events max. */));
	MCHEmul::LogSystem::_LOGSYSTEM -> setDefaultChannelId (0);

	// Read the parameters of the command line...
	MCHEmul::CommandLineArguments cmdArgs (argc, argv);
	bool eOpen = (cmdArgs.existsArgument ('o')) ? cmdArgs.argumentAsBool ('o') : false;
	unsigned int listenPort = (cmdArgs.existsArgument ('u')) ? cmdArgs.argumentAsInt ('u') : 60000;

	std::cout << "ZXSpectrumEmulator" << std::endl
	          << "Copyright (C) 2024 by Ignacio Cea" << std::endl
	          << "Standalone emulator with optional remote control." << std::endl
	          << "/h              Show startup help." << std::endl << std::endl;

	std::cout << "Remote communications" << std::endl
	          << "/o[YES|NO]      Enable remote commands through RakNet (default NO)." << std::endl
	          << "/uPORT          Select the listening port (default 60000)." << std::endl
	          << "                Only used when remote commands are enabled." << std::endl << std::endl;

	// Sets the formatter for << outputs for this emulation...
	// This line of code has to be at the beginning of every emulation 
	// as it fixes the way the internal ino of the important classes will be formatted
	MCHEmul::FormatterBuilder::instance ({ "./ZXSpectrum.fmt" });

	// Set up the emulator...
	ZXSPECTRUM::ZXSpectrumEmulator myEmulator (
		MCHEmul::CommandLineArguments (argc, argv),
		eOpen 
			? new MCHEmul::CommunicationSystem (
				new MCHEmul::PeerCommunicationChannel (listenPort, 10 /** simultaneous comms. */), 
				new ZXSPECTRUM::CommandBuilder (new MCHEmul::StandardCommandBuilder)) 
			: nullptr);
	if (!myEmulator || !myEmulator.initialize ())
		return (1); // Not possible to run the emulation. Exit with error...

	return (myEmulator.run () ? 0 /** no error. */ : 1);
}
