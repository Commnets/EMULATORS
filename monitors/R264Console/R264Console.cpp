#include "stdafx.h"

#include <CONSOLE/incs.hpp>
#include <C264/incs.hpp>

int _tmain (int argc, _TCHAR *argv [])
{
	// Read the parameters of the command line...
	MCHEmul::CommandLineArguments cmdArgs (argc, argv);
	MCHEmul::IPAddress consoleAddress = 
		(cmdArgs.existsArgument ('i')) 
			? MCHEmul::IPAddress (cmdArgs.argumentAsString ('i')) : MCHEmul::IPAddress (127, 0, 0, 1, 60000);
	unsigned int listenPort = 
		(cmdArgs.existsArgument ('p')) ? cmdArgs.argumentAsInt ('p') : 60001;

	std::cout << "R264Console" << std::endl;
	std::cout << "Copyright (C) 2023 by Ignacio Cea" << std::endl;
	std::cout << "Remote command console for the Commodore 264 series." << std::endl;
	std::cout << "/i[IPADDRESS]\tEmulator address and port (default 127.0.0.1:60000)." << std::endl;
	std::cout << "/p[PORTNUMBER]\tLocal port for replies (default 60001)." << std::endl << std::endl;

	MCHEmul::FormatterBuilder::instance ({ "./C264RConsole.fmt" });

	// Notice that the command builder passed as parameter is the one done for its parameters...
	MCHEmul::RemoteConsole myConsole (
		new C264::CommandBuilder (new MCHEmul::StandardCommandBuilder), 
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
		hC -> setHelpFile ("./C264RConsole.hlp");

	myConsole.run ();

	return (0);
}
