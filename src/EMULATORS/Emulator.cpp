#include <EMULATORS/Emulator.hpp>
#include <CORE/IO.hpp>

// ---
const unsigned char MCHEmul::Emulator::_PARAMHELP = 'h';
const unsigned char MCHEmul::Emulator::_PARAMBYTEFILE = 'f';
const unsigned char MCHEmul::Emulator::_PARAMBLOCKFILE = 'k';
const unsigned char MCHEmul::Emulator::_PARAMASMFILE = 'c';
const unsigned char MCHEmul::Emulator::_PARAMLOGLEVEL = 'l';
const unsigned char MCHEmul::Emulator::_PARAMADDRESS = 'a';
const unsigned char MCHEmul::Emulator::_PARAMADDRESSSTOP = 'd';
const unsigned char MCHEmul::Emulator::_PARAMSTOP = 's';
const unsigned char MCHEmul::Emulator::_PARAMLANGUAGE = 'i';
const unsigned char MCHEmul::Emulator::_PARAMSOUND = 'r';
const unsigned char MCHEmul::Emulator::_PARAMPERIPHERALS = 'p';
const unsigned char MCHEmul::Emulator::_PARAMCRTEFFECT = 'g';

// ---
MCHEmul::Emulator::Emulator (const MCHEmul::CommandLineArguments& args, MCHEmul::CommunicationSystem* cS)
	: _cmdlineArguments (args),
	  _communicationSystem (cS),
	  _debugLevel (MCHEmul::_DEBUGNOTHING),
	  _parser (nullptr), _compiler (nullptr),
	  _asciiToCodeConverter (nullptr),
	  _computer (nullptr),
	  _peripheralBuilder (nullptr),
	  _fileReader (nullptr),
	  _running (false),
	  _error (MCHEmul::_NOERROR)
{
	// Initialize SDL before creating the computer and its devices.
	MCHEmul::IODeviceSystem::system ();
}

// ---
MCHEmul::Emulator::~Emulator ()
{ 
	delete (_compiler);

	delete (_parser);

	delete (_communicationSystem);

	delete (_computer); 

	delete (_peripheralBuilder);

	delete (_fileReader);
}

// ---
void MCHEmul::Emulator::printOutParameters (std::ostream& o) const
{
	o << "Copyright (C) 2022 by Ignacio Cea Fornies" << std::endl << std::endl;

	o << "General options" << std::endl
	  << "/h              Show startup help." << std::endl
	  << "/iLANG          Select the machine language (default ENG)." << std::endl
	  << "/s[YES|NO]      Start with CPU execution stopped (default NO)." << std::endl
	  << "/r[YES|NO]      Enable sound output (default YES)." << std::endl
	  << "/g[YES|NO]      Enable the CRT display effect (default NO)." << std::endl
	  << "/pID[,ID...]    Connect peripherals at startup." << std::endl << std::endl;

	o << "Program loading and execution" << std::endl
	  << "/fFILE          Load a binary file containing its load address." << std::endl
	  << "/cFILE          Assemble and load an assembly source file." << std::endl
	  << "/kFILE          Load a file containing memory blocks." << std::endl
	  << "/aADDRESS       Set the initial program counter." << std::endl
	  << "                Address 0 keeps the machine's default entry point." << std::endl
	  << "/dADDR[,ADDR...] Set execution breakpoints." << std::endl
	  << "Loading order: /f, /c, /k." << std::endl
	  << "Addresses: decimal, hexadecimal ($), binary (z) or octal (leading 0)." << std::endl << std::endl;

	o << "Diagnostics" << std::endl
	  << "/lLEVEL         Select the diagnostic level (default 1)." << std::endl
	  << "                0: None. 1: Errors. 2: Dump at exit." << std::endl
	  << "                3: Errors and warnings. 4: All regular diagnostics." << std::endl
	  << "                5: Internal trace diagnostics." << std::endl << std::endl;

	o << "Syntax" << std::endl
	  << "Use lowercase option letters and attach values without spaces." << std::endl
	  << "Square brackets indicate an optional value." << std::endl
	  << "For /s, /r and /g, an omitted value means YES." << std::endl
	  << "If an option is repeated, its last value is used." << std::endl << std::endl;
}

// ---
MCHEmul::Addresses MCHEmul::Emulator::stopAddresses () const
{
	MCHEmul::Addresses result;

	MCHEmul::Attributes::const_iterator i;
	MCHEmul::Strings strs = 
		_cmdlineArguments.existsArgument (_PARAMADDRESSSTOP)
			? MCHEmul::getElementsFrom (_cmdlineArguments.argumentAsString (_PARAMADDRESSSTOP), ',') 
			: MCHEmul::Strings ();
	for (const auto& i : strs)
		result.emplace_back (MCHEmul::Address::fromStr (i));

	return (result);
}

// ---
std::vector <int> MCHEmul::Emulator::peripheralsConnected () const
{
	std::vector <int> result = { };

	MCHEmul::Attributes::const_iterator i;
	MCHEmul::Strings strs = 
		_cmdlineArguments.existsArgument (_PARAMPERIPHERALS)
			? MCHEmul::getElementsFrom (_cmdlineArguments.argumentAsString (_PARAMPERIPHERALS), ',') 
			: MCHEmul::Strings ();
	for (const auto& i : strs)
		result.emplace_back (std::atoi (i.c_str ()));

	return (result);
}

// ---
bool MCHEmul::Emulator::connectPeripheral (int id, const MCHEmul::Attributes& prms, MCHEmul::IODevice* d)
{ 
	assert (d != nullptr); 

	return (computer () -> connectPeripheral (peripherialBuilder () -> peripheral (id, computer (), prms), d)); 
}

// ---
bool MCHEmul::Emulator::connectPeripheral (int id, const MCHEmul::Attributes& prms)
{
	MCHEmul::IOPeripheral* ph = peripherialBuilder () -> peripheral (id, computer (), prms);
	if (ph == nullptr)
		return (false);

	// Look for the first one where can match...
	// ...and this is the one where to connect the peripheral...
	bool result = false;
	for (MCHEmul::IODevices::const_iterator i = computer () -> devices ().begin ();
			i != computer () -> devices ().end () && !result; i++)
		result = (*i).second -> connectPeripheral (ph);

	// Notice that the peripheral is not deleted if it is not connected,
	// It will be inserted in the list of peripherals in the builder
	// and it will be deleted when the builder is destroyed, so there is no memory leak in any case.

	return (result);
}

// ---
bool MCHEmul::Emulator::connectPeripherals 
	(std::vector <int> ids, const std::vector <MCHEmul::Attributes>& prms)
{
	std::vector <MCHEmul::Attributes> prmsC = prms;
	if (ids.size () != prms.size ())
		prmsC.resize (ids.size ()); // Using the default Attributes constructor that is n empty list...

	int ct = 0;
	bool result = true;
	for (int i : ids)
		result &= connectPeripheral (i, prmsC [ct++]);
	return (result); // If just 1 fails, all fails...
}

// ---
MCHEmul::FileData* MCHEmul::Emulator::connectDataToPeripheral (const std::string& fN, int id)
{ 
	MCHEmul::IOPeripheral* p = _computer -> peripheral (id);
	if (p == nullptr)
		return (nullptr);

	MCHEmul::FileData* result = 
		fileIO () -> readFile (fN, computer () -> cpu () -> architecture ().bigEndian ());
	if (result != nullptr)
	{
		if (!p -> connectData (result))
			return (nullptr); // There might have been created the data,
							  // but a nullptr is returns as nothing can be reused...

		_mountedFiles.insert_or_assign (id, MountedFile { fN, typeid (*result) });
	}

	return (result);
}

// ---
const MCHEmul::Emulator::MountedFile* MCHEmul::Emulator::mountedFile (int id) const
{
	const auto file = _mountedFiles.find (id);

	return (file != _mountedFiles.end () &&
		_computer != nullptr && _computer -> peripheral (id) != nullptr
			? &file -> second : nullptr);
}

// ---
MCHEmul::FileData* MCHEmul::Emulator::createEmptyDataInPeripheral (const std::string& fN, int id)
{
	MCHEmul::IOPeripheral* p = _computer -> peripheral (id);
	if (p == nullptr)
		return (nullptr);

	MCHEmul::FileData* result = p -> emptyData ();
	if (result == nullptr)
		return (nullptr);

	bool ok = fileIO () ->
		saveFile (result, fN, computer () -> cpu () -> architecture ().bigEndian ());
	if (!ok)
	{
		delete (result);

		result = nullptr;
	}
	else if (!p -> connectData (result))
		result = nullptr;
	else
		_mountedFiles.erase (id);

	return (result);
}

// ---
bool MCHEmul::Emulator::saveDataFromPeripheral (const std::string & fN, int id)
{
	MCHEmul::IOPeripheral* p = _computer -> peripheral (id);
	if (p == nullptr)
		return (false);

	// Use the mounted file when no destination is specified.
	const MCHEmul::Emulator::MountedFile* mF = mountedFile (id);
	const std::string& nF = (fN.empty () && mF != nullptr) ? mF -> _fileName : fN;
	if (nF.empty ())
		return (false);

	bool result = false;
	MCHEmul::FileData* data = p -> retrieveData ();
	if (data != nullptr)
		result = fileIO () ->
			saveFile (data, nF, computer () -> cpu () -> architecture ().bigEndian ());

	// FileIO manages the data only after saving it successfully.
	if (!result)
		delete (data);

	return (result);
}

// ---
bool MCHEmul::Emulator::clearPeripheralData ()
{
	bool result = false;

	// The file reader is created on demand.
	// There is no cache to clear until it has been created.
	if (_fileReader != nullptr)
	{
		_fileReader -> clearFilesInMemory ();

		result = true;
	}

	return (result);
}

// ---
bool MCHEmul::Emulator::disconnectPeripheral (int id)
{
	const bool result = _computer -> disconnectPeripheral (id);
	if (_computer -> peripheral (id) == nullptr)
		_mountedFiles.erase (id);

	return (result);
}

// ---
bool MCHEmul::Emulator::disconnectAllPeripherals ()
{
	const bool result = _computer -> disconnectAllPeripherals ();
	for (auto file = _mountedFiles.begin (); file != _mountedFiles.end (); )
	{
		if (_computer -> peripheral (file -> first) == nullptr)
			file = _mountedFiles.erase (file);
		else
			++file;
	}

	return (result);
}

// ---
MCHEmul::DataMemoryBlock MCHEmul::Emulator::loadBinaryFile (const std::string& fN, bool& e)
{
	MCHEmul::DataMemoryBlock result = 
		MCHEmul::DataMemoryBlock::loadBinaryFile (fN, e, 
			_computer -> cpu () -> architecture ().numberBytes (), 
			_computer -> cpu () -> architecture ().bigEndian ());

	if (!e)
		_computer -> memory () -> put ({ result });

	return (result);
}

// ---
MCHEmul::Assembler::ByteCode MCHEmul::Emulator::loadProgram (const std::string& fN, MCHEmul::Assembler::Errors& e)
{
	MCHEmul::Assembler::Compiler* c = compiler ();
	MCHEmul::Assembler::ByteCode cL = c -> compile (fN);

	if (!*c)
		e = c -> errors ();
	else
	{
		e = { };

		_computer -> memory () -> put (cL.asDataMemoryBlocks ());
		_computer -> addActions (cL.listOfActions ());
	}

	return (cL);
}

// ---
MCHEmul::DataMemoryBlocks MCHEmul::Emulator::loadBlocksFile (const std::string& fN, bool& e)
{
	MCHEmul::DataMemoryBlocks result = 
		MCHEmul::DataMemoryBlock::loadBlocksFile (fN, e, 
			_computer -> cpu () -> architecture ().numberBytes (), 
			_computer -> cpu () -> architecture ().bigEndian ());

	if (!e)
		_computer -> memory () -> put (result);

	return (result);
}

// ---
bool MCHEmul::Emulator::initialize ()
{
	// No initialization possible with errors...
	if (_error != MCHEmul::_NOERROR)
	{
		_LOG ("The emulator was not well created");

		return (false);
	}

	// Only once!
	// If the _computer variable already exists, 
	// it would mean that the initialization was already executed
	if (_computer != nullptr)
	{
		_LOG ("The emulator was was already initialized");

		return (false);
	}

	// The most important line: The computer is created!...
	computer ();

	// Before initializing it is needed to define whether...
	// ...the computer has or not to start stopped
	if (stoppedAtStarting ())
		_computer -> setNextStartStopped (true);

	/** If help is needed then no other action is executed. */
	if (helpNeeded ())
	{ 
		printOutParameters (std::cout);

		return (false);
	}

	setDebugLevel (logLevel ());

	// First of all, the computer mut be initialized...
	if (!_computer -> initialize ()) 
	{
		if (_debugLevel >= MCHEmul::_DEBUGERRORS)
			_LOG ("Error initializing computer");

		return (false);
	}

	// Initialize the communication system if it has been defined...
	if (_communicationSystem != nullptr && !_communicationSystem -> initialize ())
	{
		if (_debugLevel >= MCHEmul::_DEBUGERRORS)
			_LOG ("Error initializing communications");

		return (false);
	}

	if (_debugLevel >= MCHEmul::_DEBUGTRACEINTERNALS)
		_LOG (MCHEmul::FormatterBuilder::instance () -> 
			formatter ("Computer") -> format (computer () -> getInfoStructure ()));

	// Connect the peripherals defined...
	std::vector <int> phs; 
	if (!(phs = peripheralsConnected ()).empty ())
	{
		bool e = true;
		for (int i : phs)
			e &= connectPeripheral (i, { });
		if (!e && _debugLevel >= MCHEmul::_DEBUGERRORS)
			_LOG ("There are peripherals not connected. Verify");
	}

	// Load a byte file if defined...
	if (byteFileName () != "")
	{
		bool e = false;
		loadBinaryFile (byteFileName (), e);
		if (e)
		{
			if (_debugLevel >= MCHEmul::_DEBUGERRORS)
				_LOG ("Error loading file:" + byteFileName ());

			return (false);
		}
	}

	// Load an assembler file (and compile if) if defined...
	if (asmFileName () != "")
	{
		MCHEmul::Assembler::Errors e;
		MCHEmul::Assembler::ByteCode cL = loadProgram (asmFileName (), e);
		if (!e.empty ())
		{
			if (_debugLevel >= MCHEmul::_DEBUGERRORS)
				for (const auto& i : e)
					_LOG (i.asString ());

			return (false);
		}
		else
		{
			if (_debugLevel >= MCHEmul::_DEBUGALL)
				for (const auto& i : cL._lines)
					_LOG (MCHEmul::removeAll0 (i.asString (MCHEmul::UByte::OutputFormat::_HEXA, '\0')));
		}
	}

	// Load the block data file if defined...
	if (blockFileName () != "")
	{
		bool e = false;
		loadBlocksFile (blockFileName (), e);
		if (e)
		{
			if (_debugLevel >= MCHEmul::_DEBUGERRORS)
				_LOG ("Error loading file:" + blockFileName ());

			return (false);
		}
	}

	// The address where to start the executed if fixed if defined...
	if (startingAddress () != MCHEmul::Address ())
		_computer -> setStartingAddress (startingAddress ());

	// Same with the stop points...
	MCHEmul::Addresses adrs;
	if (!(adrs = stopAddresses ()).empty ())
	{
		MCHEmul::Computer::MapOfActions acts;
		for (const auto& i : adrs)
			acts.insert (MCHEmul::Computer::MapOfActions::value_type (i, MCHEmul::Computer::_ACTIONSTOP));
		_computer -> addActions (acts);
	}

	// There is another option to activate (by default) or desactivate the sound when starting...
	if (!soundAtStarting () && _computer -> sound () != nullptr)
		_computer -> sound () -> setSilence (true);

	// Last option is to activate or desactivate (by default) the sound when starting...
	if (CRTEffectAtStarting() && _computer -> screen () != nullptr)
		_computer -> screen () -> setCRTEffect (true);

	_computer -> startsSpeedClock ();

	return (true);
}

// ---
bool MCHEmul::Emulator::run ()
{
	do
	{
		// Is the emulation is comming from a restarting?
		if (computer () -> restartAfterExit ())
		{ 
			// Once is enough...
			computer () -> setRestartAfterExit (false, 1 /** Full, but without memory. */);
			// ...and whether running again will depens on the restart...
			computer () -> setExit (!computer () -> restart ());
		}

		_running = true;

		computer () -> startsSpeedClock ();

		while (runCycle (/** no action. */) && 
			   !computer () -> exit ());

		_running = false;
	} 
	while (computer () -> restartAfterExit ());

	if (_communicationSystem != nullptr)
		_communicationSystem -> finalize ();

	// When exiting a dump is done if either there was an error 
	// or the right debug level was selected...
	bool result = (_computer -> error () != MCHEmul::_NOERROR);
	if (_debugLevel >= MCHEmul::_DUMPATEXIT || !result)
		_LOG (MCHEmul::removeAll0 (MCHEmul::FormatterBuilder::instance () -> 
			formatter ("Computer") -> format (_computer -> getInfoStructure ())));
	return (result);
}

// ---
bool MCHEmul::Emulator::runCycle (unsigned int a)
{
	bool result = true;

	if (_communicationSystem != nullptr)
	{
		if (!_communicationSystem -> processMessagesOn (computer ()) &&
			_debugLevel >= MCHEmul::_DEBUGERRORS)
				_LOG ("Error Processing Messages");
	}

	result &= computer () -> runComputerCycle (a);
	result &= computer () -> runIOCycle ();
	result &= additionalRunCycle ();

	return (result);
}

// ---
MCHEmul::Assembler::Parser* MCHEmul::Emulator::createParser () const 
{ 
	Assembler::Parser* r = 
		new MCHEmul::Assembler::Parser (_computer -> cpu (), asciiToCodeConverter ());
	
	r -> setPrintOutProcess (true); // To print out the parsing process...
	
	return (r); 
}
