#include "stdafx.h"

#include <CONSOLE/incs.hpp>
#include <ZXSpectrum/incs.hpp>

int _tmain (int argc, _TCHAR *argv [])
{
	// Read the parameters of the command line...
	MCHEmul::CommandLineArguments cmdArgs (argc, argv);
	MCHEmul::IPAddress consoleAddress = 
		(cmdArgs.existsArgument ('i')) 
			? MCHEmul::IPAddress (cmdArgs.argumentAsString ('i')) : MCHEmul::IPAddress (127, 0, 0, 1, 60000);
	unsigned int listenPort = 
		(cmdArgs.existsArgument ('p')) ? cmdArgs.argumentAsInt ('p') : 60001;

	std::cout << "RZXSpectrumConsole" << std::endl;
	std::cout << "Copyright (C) 2024 by Ignacio Cea" << std::endl;
	std::cout << "It can send instructions to a ZXSpectrum emulator and receive the answers from it" << std::endl;
	std::cout << "/h\t\tJust for help" << std::endl; 
	std::cout << "/i[IPADDRESS]\tAddress of the ZX Spectrum emulator to monitor (xxx (1 to 255).xxx.xxx.xxx:xxxxx (0 - 65535)" << std::endl;
	std::cout << "\t\tBy default 60000. Above 1000 recommended" << std::endl;
	std::cout << "/p[PORTNUMBER]\tPort where to listen the answers from it (0 - 65535)" << std::endl;
	std::cout << "\t\tBy default 60001. Above 1000 recommended" << std::endl << std::endl;

	// The formatter for the messages related with the ZX Spectrum...
	MCHEmul::FormatterBuilder::instance ({ "./ZXSpectrumRConsole.fmt" });

	// This remote console is only for ZX Spectrum systems
	// Notice that the command builder passed as parameter is the one done for its parameters...
	MCHEmul::RemoteConsole myConsole (
		new ZXSPECTRUM::CommandBuilder (new MCHEmul::StandardCommandBuilder), 
		new MCHEmul::Win32ConsoleKeys,
		new MCHEmul::CommunicationSystem (
			new MCHEmul::PeerCommunicationChannel (listenPort, 10 /** simultaneous comms. */), 
			new MCHEmul::CommsSystemAnswerCommandBuilder), 
		consoleAddress);

	// In the remote console, the help file is the specific one for the console..
	// ...because not all commands are available in the remote console, and some of them have different parameters...
	MCHEmul::HelpCommand* hC = 
		dynamic_cast <MCHEmul::HelpCommand*> (myConsole.commandBuilder () -> command ("HELP"));
	if (hC != nullptr) // It has to be defined obviously!
		hC -> setHelpFile ("./ZXSpectrumRConsole.hlp");

	myConsole.run ();

	return (0);
}
