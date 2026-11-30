#include <FZ80/CZ80.hpp>
#include <FZ80/Instructions.hpp>

const std::string FZ80::CZ80::_CARRYFLAGNAME = "C";
const std::string FZ80::CZ80::_NEGATIVEFLAGNAME = "N";
const std::string FZ80::CZ80::_PARITYOVERFLOWFLAGNAME = "PO";
const std::string FZ80::CZ80::_BIT3FLAGNAME = "X";
const std::string FZ80::CZ80::_HALFCARRYFLAGNAME = "H";
const std::string FZ80::CZ80::_BIT5FLAGNAME = "Y";
const std::string FZ80::CZ80::_ZEROFLAGNAME = "Z";
const std::string FZ80::CZ80::_SIGNFLAGNAME = "S";

// ---
MCHEmul::InfoStructure FZ80::Z80Port::getInfoStructure () const
{
	MCHEmul::InfoStructure result;

	result.add ("ID", _id);
	result.add ("NAME", _name);
	result.add ("ATTRS", _attributes);

	return (result);
}

const MCHEmul::Attributes FZ80::CZ80::_DEFAULTATTRIBUTES =
	{ { "Code", "Z80" },
	  { "Manufacturer", "Zilog" },
	  { "Year", "1976" },
	  { "Speed Range", "2.5 - 10 MHz" } };

// ---
FZ80::CZ80::CZ80 (int id, const Z80PortsMap& pts,
		const MCHEmul::Attributes& attrs, unsigned int opcodeFetchWaitStates)
	: MCHEmul::CPU (id,
		FZ80::CZ80::createArchitecture (),
		FZ80::CZ80::createInternalRegisters (), 
		FZ80::CZ80::createStatusRegister (),
		FZ80::CZ80::createInstructions (opcodeFetchWaitStates),
		attrs),
	  _afRegister  ({ &aRegister   (), &fRegister   () }),
	  _bcRegister  ({ &bRegister   (), &cRegister   () }),
	  _deRegister  ({ &dRegister   (), &eRegister   () }),
	  _hlRegister  ({ &hRegister   (), &lRegister   () }),
	  _afpRegister ({ &apRegister  (), &fpRegister  () }),
	  _bcpRegister ({ &bpRegister  (), &cpRegister  () }),
	  _depRegister ({ &dpRegister  (), &epRegister  () }),
	  _hlpRegister ({ &hpRegister  (), &lpRegister  () }),
	  _ixRegister  ({ &ixhRegister (), &ixlRegister () }),
	  _iyRegister  ({ &iyhRegister (), &iylRegister () }),
	  _irRegister  ({ &iRegister   (), &rRegister   () }),
	  _IFF1 (false), _IFF2 (false), _instAfterEIToLaunchINT (0),
	  _haltActive (false),
	  _ports (pts),
	  _portsRaw (256, FZ80::Z80PortsPlainList ()),
	  _pendingAccess ()
{
	// The reference to the memory has not set still here...
	// It is linked to the CPU at computer (class) level!

	assignPorts (pts);
}

// ---
void FZ80::CZ80::aknowledgeInterrupt (const MCHEmul::CPUInterruptRequest& iR)
{
	if (iR.type () != FZ80::INTInterrupt::_ID)
		return;

	assert (iR.data ().size () <= 1);

	// An empty request represents an undriven acknowledge bus. The default
	// high value matches a bare Z80 system and the ZX Spectrum at frame INT.
	static_cast <FZ80::INTInterrupt*> (interrupt (FZ80::INTInterrupt::_ID)) ->
		setDataBusValue (iR.data ().size () == 0
			? MCHEmul::UByte::_FF : iR.data ()[0]);
}

// ---
void FZ80::CZ80::addPorts (const FZ80::Z80PortsMap& pts)
{
	for (const auto& i : pts)
	{ 
		Z80PortsPlainList& pR = _portsRaw [(size_t) i.first];
		// If the port to add, didn't exist already at the position requested... 
		if (std::find (pR.begin (), pR.end (), i.second) == pR.end ())
		{ 
			// ...it is added in the whole list...
			_ports.insert (Z80PortsMap::value_type (i.first, i.second));
			// ...and in the quicker access too!
			pR.emplace_back (i.second);

			// Dont forget to assign the CPU to the port...
			i.second -> _cpu = this;
		}
	}
}

// ---
FZ80::CZ80::IOAccessTiming FZ80::CZ80::calculateIOAccessTiming
	(const FZ80::Instruction& instruction,
	 const FZ80::Z80Port::Access& access, unsigned int cC)
{
	const FZ80::MCyclesData& timing =
		instruction.mCyclesData (instruction.executedMCyclesStructure ());

	assert (timing.ioCycles ().size () == 1);

	const FZ80::MCycleData& io = timing.cycleData (timing.ioCycles ()[0]);
	IOAccessTiming result;

	result._port = additionalClockCyclesForIO
		(access._address, (unsigned char) (access._address & 0x00ff),
		 cC + (unsigned int) (io._contentionCycle));

	return (result);
}

// ---
bool FZ80::CZ80::schedulePortAccess (const FZ80::Z80Port::Access& a)
{
	// Never overwrite an unfinished transaction: later instructions must not
	// proceed using a register or memory value whose input is still pending.
	if (hasPendingPortAccess ())
		return (false);

	// A read needs an instruction responsible for completing its effects.
	// An empty or unknown access type cannot become a pending transaction.
	if (a._type != FZ80::Z80Port::Access::Type::_READ &&
		a._type != FZ80::Z80Port::Access::Type::_WRITE)
		return (false);
	if (a._type == FZ80::Z80Port::Access::Type::_READ &&
		a._instruction == nullptr)
		return (false);

	_pendingAccess = a;

	return (true);
}

// ---
void FZ80::CZ80::executeBufferedCommands (bool force)
{
	// Preserve the existing memory-release behavior and commit writes
	// that precede the pending port transaction.
	MCHEmul::CPU::executeBufferedCommands (force);

	// The initial flush of a CPU batch can occur inside an instruction.
	// Debugger forcing must not complete its port access prematurely.
	if (!hasPendingPortAccess () ||
		_currentInstruction != nullptr ||
		_currentInterrupt != nullptr)
		return;

	executePendingPortAccess ();

	// Completing a block input can enqueue its write to the original (HL).
	// Release that write before the next instruction or interrupt starts.
	MCHEmul::CPU::executeBufferedCommands (force);
}

// ---
bool FZ80::CZ80::initialize ()
{
	// Reset cancels unfinished port work; it must never replay an old access.
	clearPendingPortAccess ();

	if (!MCHEmul::CPU::initialize ())
		return (false);

	// The Z80 execute every instruction in several Machine Instructions.
	// Every Machine Cycle is divided in different T Cycles.
	// Usually the machine cycle that actualized the memory is the last one.
	// So the set access to the memory has been declared to be buffered..
	MCHEmul::Memory::configuration ().setBufferMemorySetCommands (true);

	setINTMode (0);
	_IFF1 = false;
	_IFF2 = false;
	_haltActive = false;

	// The same behaviour could be initialized more than once!
	for (auto& i : _ports)
		i.second -> initialize ();

	return (true);
}

// ---
MCHEmul::InfoStructure FZ80::CZ80::getInfoStructure () const
{
	MCHEmul::InfoStructure result = std::move (MCHEmul::CPU::getInfoStructure ());

	// Add info about the status of special variables in the Z80..
	result.add ("IFF1",		_IFF1);
	result.add ("IFF2",		_IFF2);
	result.add ("HALT",		_haltActive);

	// Add info about the ports managed by the CPU...
	unsigned char ct = 0;
	MCHEmul::InfoStructure pts;
	for (const auto& i : _ports)
		pts.add (std::to_string (ct++), i.second -> getInfoStructure ());
	result.add ("Ports", pts);

	return (result);
}

// ---
void FZ80::CZ80::deletePorts ()
{
	// Creates a list of the Ports to delete with no repetition!
	FZ80::Z80PortsPlainList pDel;
	for (const auto& i : _ports)
		if (std::find (pDel.begin (), pDel.end (), i.second) == pDel.end ())
			pDel.emplace_back (i.second);
	// ...and delete them!
	for (const auto& i : pDel)
		delete (i);
}

// ---
inline void FZ80::CZ80::assignPorts (const Z80PortsMap& pm)
{
	deletePorts ();

	_ports = pm;

	// The map of ports is converted into a list (raw) of ports...
	// There acn be more than 1 port per id!
	for (unsigned short i = 0; i < 256; i++)
	{ 
		auto lP = pm.equal_range ((unsigned char) i); // To get all ports for that specific id!
		for (FZ80::Z80PortsMap::const_iterator j = lP.first; j != lP.second; j++)
			_portsRaw [(size_t) i].emplace_back (j -> second);
	}

	// All ports are assigned to this object...
	for (unsigned short i = 0; i < 256; i++)
		for (const auto& j : _portsRaw [(size_t) i])
			j -> _cpu = this;
}

// ---
void FZ80::CZ80::executePendingPortAccess ()
{
	if (!hasPendingPortAccess ())
		return;

	// Derive the routing selector from the captured full address.
	// Never reconstruct it from registers that preparation may have changed.
	unsigned char p = (unsigned char) (_pendingAccess._address & 0x00ff);

	switch (_pendingAccess._type)
	{
		case FZ80::Z80Port::Access::Type::_READ:
			{
				// schedulePortAccess guarantees an input completion owner.
				assert (_pendingAccess._instruction != nullptr);

				MCHEmul::UByte v =
					portValue (_pendingAccess._address, p);

				// Complete register, flag or memory effects without reading
				// the port again or adding instruction cycles.
				_pendingAccess._instruction -> completePortRead
					(v, _pendingAccess._readContext);
			}

			break;

		case FZ80::Z80Port::Access::Type::_WRITE:
			{
				// Keep the existing fan-out to every associated port object.
				setPortValue
					(_pendingAccess._address, p, _pendingAccess._value);
			}

			break;

		default:
			{
				// Empty accesses were handled above; scheduling rejects
				// any other unsupported access type.
				assert (false);

				return;
			}

			break;
	}

	// Retain the record throughout completion, then release the slot.
	// Port handlers and completion methods must not reenter CPU flushing.
	clearPendingPortAccess ();
}

// ---
MCHEmul::CPUArchitecture FZ80::CZ80::createArchitecture ()
{
	return (
		MCHEmul::CPUArchitecture 
			(2 /** 2 bytes = 16 bites */, 
			 1 /** bytes per instruction */, 
			 false /** Little endian. */, 
			 { { "Family", "Z80" } }));
}

// ---
MCHEmul::Registers FZ80::CZ80::createInternalRegisters ()
{
	return (MCHEmul::Registers
			({ 
			   // Main Registers...
			   MCHEmul::Register ((int) _AREGISTER,		"A",	{ MCHEmul::UByte::_0 } /** 1 byte long */),
			   // F is the status register...
			   MCHEmul::Register ((int) _BREGISTER,		"B",	{ MCHEmul::UByte::_0 } /** 1 byte long */),
			   MCHEmul::Register ((int) _CREGISTER,		"C",	{ MCHEmul::UByte::_0 } /** 1 byte long */),
			   MCHEmul::Register ((int) _DREGISTER,		"D",	{ MCHEmul::UByte::_0 } /** 1 byte long */),
			   MCHEmul::Register ((int) _EREGISTER,		"E",	{ MCHEmul::UByte::_0 } /** 1 byte long */),
			   MCHEmul::Register ((int) _HREGISTER,		"H",	{ MCHEmul::UByte::_0 } /** 1 byte long */),
			   MCHEmul::Register ((int) _LREGISTER,		"L",	{ MCHEmul::UByte::_0 } /** 1 byte long */),
			   // Main Registers Copy...
			   MCHEmul::Register ((int) _APREGISTER,	"AP",	{ MCHEmul::UByte::_0 } /** 1 byte long */),
			   MCHEmul::Register ((int) _FPREGISTER,	"FP",	{ MCHEmul::UByte::_0 } /** 1 byte long */),
			   MCHEmul::Register ((int) _BPREGISTER,	"BP",	{ MCHEmul::UByte::_0 } /** 1 byte long */),
			   MCHEmul::Register ((int) _CPREGISTER,	"CP",	{ MCHEmul::UByte::_0 } /** 1 byte long */),
			   MCHEmul::Register ((int) _DPREGISTER,	"DP",	{ MCHEmul::UByte::_0 } /** 1 byte long */),
			   MCHEmul::Register ((int) _EPREGISTER,	"EP",	{ MCHEmul::UByte::_0 } /** 1 byte long */),
			   MCHEmul::Register ((int) _HPREGISTER,	"HP",	{ MCHEmul::UByte::_0 } /** 1 byte long */),
			   MCHEmul::Register ((int) _LPREGISTER,	"LP",	{ MCHEmul::UByte::_0 } /** 1 byte long */),
			   // Index Registers...
			   MCHEmul::Register ((int) _IXHREGISTER,	"IXH",	{ MCHEmul::UByte::_0 } /** 1 byte long */),
			   MCHEmul::Register ((int) _IXLREGISTER,	"IXL",	{ MCHEmul::UByte::_0 } /** 1 byte long */),
			   MCHEmul::Register ((int) _IYHREGISTER,	"IYH",	{ MCHEmul::UByte::_0 } /** 1 byte long */),
			   MCHEmul::Register ((int) _IYLREGISTER,	"IYL",	{ MCHEmul::UByte::_0 } /** 1 byte long */),
			   // Special Registers...
			   MCHEmul::Register ((int) _IREGISTER,		"I",	{ MCHEmul::UByte::_0 } /** 1 byte long */),
			   MCHEmul::Register ((int) _RREGISTER,		"R",	{ MCHEmul::UByte::_0 } /** 1 byte long */)
			 }));
}

// ---
MCHEmul::StatusRegister FZ80::CZ80::createStatusRegister ()
{
	return (MCHEmul::StatusRegister 
			(
				1 /** 1 byte long */,
				{ { _CARRYFLAGNAME, _CARRYFLAG /** bit number */ },			// Carry flag
				  { _NEGATIVEFLAGNAME, _NEGATIVEFLAG },						// Negative flag
				  { _PARITYOVERFLOWFLAGNAME, _PARITYOVERFLOWFLAG },			// Parity Overflow flag
				  { _BIT3FLAGNAME, 3 },										// Not used... unless in undocumented
				  { _HALFCARRYFLAGNAME, _HALFCARRYFLAG },					// Half Carry flag
				  { _BIT5FLAGNAME, 5 },										// Not used... unless in undocumented
				  { _ZEROFLAGNAME, _ZEROFLAG },								// Zero flag
				  { _SIGNFLAGNAME, _SIGNFLAG } }));							// Sign flag
}

// ---
MCHEmul::Instructions FZ80::CZ80::createInstructions (unsigned int opcodeFetchWaitStates)
{
	MCHEmul::Instructions result;

	// First creates, the groups of instructions....
	MCHEmul::Instructions CBInstructions;	// Bit instructions
	MCHEmul::Instructions DDInstructions;	// IX Instructions
	MCHEmul::Instructions DDCBInstructions; // IX Bit Instructions
	MCHEmul::Instructions EDInstructions;	// Miscelaneous Instructions
	MCHEmul::Instructions FDInstructions;	// IY Instructions
	MCHEmul::Instructions FDCBInstructions; // IY Bit Instructions

	// ---
	// LD
	result [0x3E]				= new FZ80::LD_A (opcodeFetchWaitStates);
	DDInstructions [0xDD3E]		= new FZ80::U1LD_A (opcodeFetchWaitStates);							// Undocumented
	FDInstructions [0xFD3E]		= new FZ80::U2LD_A (opcodeFetchWaitStates);							// Undocumented
	result [0x7F]				= new FZ80::LD_AFromA (opcodeFetchWaitStates);
	DDInstructions [0xDD7F]		= new FZ80::U1LD_AFromA (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD7F]		= new FZ80::U2LD_AFromA (opcodeFetchWaitStates);					// Undocumented
	result [0x78]				= new FZ80::LD_AFromB (opcodeFetchWaitStates);
	DDInstructions [0xDD78]		= new FZ80::U1LD_AFromB (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD78]		= new FZ80::U2LD_AFromB (opcodeFetchWaitStates);					// Undocumented
	result [0x79]				= new FZ80::LD_AFromC (opcodeFetchWaitStates);
	DDInstructions [0xDD79]		= new FZ80::U1LD_AFromC (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD79]		= new FZ80::U2LD_AFromC (opcodeFetchWaitStates);					// Undocumented
	result [0x7A]				= new FZ80::LD_AFromD (opcodeFetchWaitStates);
	DDInstructions [0xDD7A]		= new FZ80::U1LD_AFromD (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD7A]		= new FZ80::U2LD_AFromD (opcodeFetchWaitStates);					// Undocumented
	result [0x7B]				= new FZ80::LD_AFromE (opcodeFetchWaitStates);
	DDInstructions [0xDD7B]		= new FZ80::U1LD_AFromE (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD7B]		= new FZ80::U2LD_AFromE (opcodeFetchWaitStates);					// Undocumented
	result [0x7C]				= new FZ80::LD_AFromH (opcodeFetchWaitStates);
	result [0x7D]				= new FZ80::LD_AFromL (opcodeFetchWaitStates);
	EDInstructions [0xED57]		= new FZ80::LD_AFromI (opcodeFetchWaitStates);
	EDInstructions [0xED5F]		= new FZ80::LD_AFromR (opcodeFetchWaitStates);
	result [0x7E]				= new FZ80::LD_AFromAddressHL (opcodeFetchWaitStates);
	result [0x0A]				= new FZ80::LD_AFromAddressBC (opcodeFetchWaitStates);
	result [0x1A]				= new FZ80::LD_AFromAddressDE (opcodeFetchWaitStates);
	DDInstructions [0xDD7E]		= new FZ80::LD_AFromAddressIndexIX (opcodeFetchWaitStates);
	FDInstructions [0xFD7E]		= new FZ80::LD_AFromAddressIndexIY (opcodeFetchWaitStates);
	result [0x3A]				= new FZ80::LD_AFromAddress (opcodeFetchWaitStates);
	DDInstructions [0xDD7C]		= new FZ80::LD_AFromIXH (opcodeFetchWaitStates);					// Undocumented
	DDInstructions [0xDD7D]		= new FZ80::LD_AFromIXL (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD7C]		= new FZ80::LD_AFromIYH (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD7D]		= new FZ80::LD_AFromIYL (opcodeFetchWaitStates);					// Undocumented
	result [0x06]				= new FZ80::LD_B (opcodeFetchWaitStates);
	DDInstructions [0xDD06]		= new FZ80::U1LD_B (opcodeFetchWaitStates);							// Undocumented
	FDInstructions [0xFD06]		= new FZ80::U2LD_B (opcodeFetchWaitStates);							// Undocumented
	result [0x47]				= new FZ80::LD_BFromA (opcodeFetchWaitStates);
	DDInstructions [0xDD47]		= new FZ80::U1LD_BFromA (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD47]		= new FZ80::U2LD_BFromA (opcodeFetchWaitStates);					// Undocumented
	result [0x40]				= new FZ80::LD_BFromB (opcodeFetchWaitStates);
	DDInstructions [0xDD40]		= new FZ80::U1LD_BFromB (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD40]		= new FZ80::U2LD_BFromB (opcodeFetchWaitStates);					// Undocumented
	result [0x41]				= new FZ80::LD_BFromC (opcodeFetchWaitStates);
	DDInstructions [0xDD41]		= new FZ80::U1LD_BFromC (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD41]		= new FZ80::U2LD_BFromC (opcodeFetchWaitStates);					// Undocumented
	result [0x42]				= new FZ80::LD_BFromD (opcodeFetchWaitStates);
	DDInstructions [0xDD42]		= new FZ80::U1LD_BFromD (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD42]		= new FZ80::U2LD_BFromD (opcodeFetchWaitStates);					// Undocumented
	result [0x43]				= new FZ80::LD_BFromE (opcodeFetchWaitStates);
	DDInstructions [0xDD43]		= new FZ80::U1LD_BFromE (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD43]		= new FZ80::U2LD_BFromE (opcodeFetchWaitStates);					// Undocumented
	result [0x44]				= new FZ80::LD_BFromH (opcodeFetchWaitStates);
	result [0x45]				= new FZ80::LD_BFromL (opcodeFetchWaitStates);
	result [0x46]				= new FZ80::LD_BFromAddressHL (opcodeFetchWaitStates);
	DDInstructions [0xDD46]		= new FZ80::LD_BFromAddressIndexIX (opcodeFetchWaitStates);
	FDInstructions [0xFD46]		= new FZ80::LD_BFromAddressIndexIY (opcodeFetchWaitStates);
	DDInstructions [0xDD44]		= new FZ80::LD_BFromIXH (opcodeFetchWaitStates);					// Undocumented
	DDInstructions [0xDD45]		= new FZ80::LD_BFromIXL (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD44]		= new FZ80::LD_BFromIYH (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD45]		= new FZ80::LD_BFromIYL (opcodeFetchWaitStates);					// Undocumented
	result [0x0E]				= new FZ80::LD_C (opcodeFetchWaitStates);
	DDInstructions [0xDD0E]		= new FZ80::U1LD_C (opcodeFetchWaitStates);							// Undocumented
	FDInstructions [0xFD0E]		= new FZ80::U2LD_C (opcodeFetchWaitStates);							// Undocumented
	result [0x4F]				= new FZ80::LD_CFromA (opcodeFetchWaitStates);
	DDInstructions [0xDD4F]		= new FZ80::U1LD_CFromA (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD4F]		= new FZ80::U2LD_CFromA (opcodeFetchWaitStates);					// Undocumented
	result [0x48]				= new FZ80::LD_CFromB (opcodeFetchWaitStates);
	DDInstructions [0xDD48]		= new FZ80::U1LD_CFromB (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD48]		= new FZ80::U2LD_CFromB (opcodeFetchWaitStates);					// Undocumented
	result [0x49]				= new FZ80::LD_CFromC (opcodeFetchWaitStates);
	DDInstructions [0xDD49]		= new FZ80::U1LD_CFromC (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD49]		= new FZ80::U2LD_CFromC (opcodeFetchWaitStates);					// Undocumented
	result [0x4A]				= new FZ80::LD_CFromD (opcodeFetchWaitStates);
	DDInstructions [0xDD4A]		= new FZ80::U1LD_CFromD (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD4A]		= new FZ80::U2LD_CFromD (opcodeFetchWaitStates);					// Undocumented
	result [0x4B]				= new FZ80::LD_CFromE (opcodeFetchWaitStates);
	DDInstructions [0xDD4B]		= new FZ80::U1LD_CFromE (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD4B]		= new FZ80::U2LD_CFromE (opcodeFetchWaitStates);					// Undocumented
	result [0x4C]				= new FZ80::LD_CFromH (opcodeFetchWaitStates);
	result [0x4D]				= new FZ80::LD_CFromL (opcodeFetchWaitStates);
	result [0x4E]				= new FZ80::LD_CFromAddressHL (opcodeFetchWaitStates);
	DDInstructions [0xDD4E]		= new FZ80::LD_CFromAddressIndexIX (opcodeFetchWaitStates);
	FDInstructions [0xFD4E]		= new FZ80::LD_CFromAddressIndexIY (opcodeFetchWaitStates);
	DDInstructions [0xDD4C]		= new FZ80::LD_CFromIXH (opcodeFetchWaitStates);					// Undocumented
	DDInstructions [0xDD4D]		= new FZ80::LD_CFromIXL (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD4C]		= new FZ80::LD_CFromIYH (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD4D]		= new FZ80::LD_CFromIYL (opcodeFetchWaitStates);					// Undocumented
	result [0x16]				= new FZ80::LD_D (opcodeFetchWaitStates);
	DDInstructions [0xDD16]		= new FZ80::U1LD_D (opcodeFetchWaitStates);							// Undocumented
	FDInstructions [0xFD16]		= new FZ80::U2LD_D (opcodeFetchWaitStates);							// Undocumented
	result [0x57]				= new FZ80::LD_DFromA (opcodeFetchWaitStates);
	DDInstructions [0xDD57]		= new FZ80::U1LD_DFromA (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD57]		= new FZ80::U2LD_DFromA (opcodeFetchWaitStates);					// Undocumented
	result [0x50]				= new FZ80::LD_DFromB (opcodeFetchWaitStates);
	DDInstructions [0xDD50]		= new FZ80::U1LD_DFromB (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD50]		= new FZ80::U2LD_DFromB (opcodeFetchWaitStates);					// Undocumented
	result [0x51]				= new FZ80::LD_DFromC (opcodeFetchWaitStates);
	DDInstructions [0xDD51]		= new FZ80::U1LD_DFromC (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD51]		= new FZ80::U2LD_DFromC (opcodeFetchWaitStates);					// Undocumented
	result [0x52]				= new FZ80::LD_DFromD (opcodeFetchWaitStates);
	DDInstructions [0xDD52]		= new FZ80::U1LD_DFromD (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD52]		= new FZ80::U2LD_DFromD (opcodeFetchWaitStates);					// Undocumented
	result [0x53]				= new FZ80::LD_DFromE (opcodeFetchWaitStates);
	DDInstructions [0xDD53]		= new FZ80::U1LD_DFromE (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD53]		= new FZ80::U2LD_DFromE (opcodeFetchWaitStates);					// Undocumented
	result [0x54]				= new FZ80::LD_DFromH (opcodeFetchWaitStates);
	result [0x55]				= new FZ80::LD_DFromL (opcodeFetchWaitStates);
	result [0x56]				= new FZ80::LD_DFromAddressHL (opcodeFetchWaitStates);
	DDInstructions [0xDD56]		= new FZ80::LD_DFromAddressIndexIX (opcodeFetchWaitStates);
	FDInstructions [0xFD56]		= new FZ80::LD_DFromAddressIndexIY (opcodeFetchWaitStates);
	DDInstructions [0xDD54]		= new FZ80::LD_DFromIXH (opcodeFetchWaitStates);					// Undocumented
	DDInstructions [0xDD55]		= new FZ80::LD_DFromIXL (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD54]		= new FZ80::LD_DFromIYH (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD55]		= new FZ80::LD_DFromIYL (opcodeFetchWaitStates);					// Undocumented
	result [0x1E]				= new FZ80::LD_E (opcodeFetchWaitStates);
	DDInstructions [0xDD1E]		= new FZ80::U1LD_E (opcodeFetchWaitStates);							// Undocumented
	FDInstructions [0xFD1E]		= new FZ80::U2LD_E (opcodeFetchWaitStates);							// Undocumented
	result [0x5F]				= new FZ80::LD_EFromA (opcodeFetchWaitStates);
	DDInstructions [0xDD5F]		= new FZ80::U1LD_EFromA (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD5F]		= new FZ80::U2LD_EFromA (opcodeFetchWaitStates);					// Undocumented
	result [0x58]				= new FZ80::LD_EFromB (opcodeFetchWaitStates);
	DDInstructions [0xDD58]		= new FZ80::U1LD_EFromB (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD58]		= new FZ80::U2LD_EFromB (opcodeFetchWaitStates);					// Undocumented
	result [0x59]				= new FZ80::LD_EFromC (opcodeFetchWaitStates);
	DDInstructions [0xDD59]		= new FZ80::U1LD_EFromC (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD59]		= new FZ80::U2LD_EFromC (opcodeFetchWaitStates);					// Undocumented
	result [0x5A]				= new FZ80::LD_EFromD (opcodeFetchWaitStates);
	DDInstructions [0xDD5A]		= new FZ80::U1LD_EFromD (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD5A]		= new FZ80::U2LD_EFromD (opcodeFetchWaitStates);					// Undocumented
	result [0x5B]				= new FZ80::LD_EFromE (opcodeFetchWaitStates);
	DDInstructions [0xDD5B]		= new FZ80::U1LD_EFromE (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD5B]		= new FZ80::U2LD_EFromE (opcodeFetchWaitStates);					// Undocumented
	result [0x5C]				= new FZ80::LD_EFromH (opcodeFetchWaitStates);
	result [0x5D]				= new FZ80::LD_EFromL (opcodeFetchWaitStates);
	result [0x5E]				= new FZ80::LD_EFromAddressHL (opcodeFetchWaitStates);
	DDInstructions [0xDD5E]		= new FZ80::LD_EFromAddressIndexIX (opcodeFetchWaitStates);
	FDInstructions [0xFD5E]		= new FZ80::LD_EFromAddressIndexIY (opcodeFetchWaitStates);
	DDInstructions [0xDD5C]		= new FZ80::LD_EFromIXH (opcodeFetchWaitStates);					// Undocumented
	DDInstructions [0xDD5D]		= new FZ80::LD_EFromIXL (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD5C]		= new FZ80::LD_EFromIYH (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD5D]		= new FZ80::LD_EFromIYL (opcodeFetchWaitStates);					// Undocumented
	result [0x26]				= new FZ80::LD_H (opcodeFetchWaitStates);
	result [0x67]				= new FZ80::LD_HFromA (opcodeFetchWaitStates);
	result [0x60]				= new FZ80::LD_HFromB (opcodeFetchWaitStates);
	result [0x61]				= new FZ80::LD_HFromC (opcodeFetchWaitStates);
	result [0x62]				= new FZ80::LD_HFromD (opcodeFetchWaitStates);
	result [0x63]				= new FZ80::LD_HFromE (opcodeFetchWaitStates);
	result [0x64]				= new FZ80::LD_HFromH (opcodeFetchWaitStates);
	result [0x65]				= new FZ80::LD_HFromL (opcodeFetchWaitStates);
	result [0x66]				= new FZ80::LD_HFromAddressHL (opcodeFetchWaitStates);
	DDInstructions [0xDD66]		= new FZ80::LD_HFromAddressIndexIX (opcodeFetchWaitStates);
	FDInstructions [0xFD66]		= new FZ80::LD_HFromAddressIndexIY (opcodeFetchWaitStates);
	result [0x2E]				= new FZ80::LD_L (opcodeFetchWaitStates);
	result [0x6F]				= new FZ80::LD_LFromA (opcodeFetchWaitStates);
	result [0x68]				= new FZ80::LD_LFromB (opcodeFetchWaitStates);
	result [0x69]				= new FZ80::LD_LFromC (opcodeFetchWaitStates);
	result [0x6A]				= new FZ80::LD_LFromD (opcodeFetchWaitStates);
	result [0x6B]				= new FZ80::LD_LFromE (opcodeFetchWaitStates);
	result [0x6C]				= new FZ80::LD_LFromH (opcodeFetchWaitStates);
	result [0x6D]				= new FZ80::LD_LFromL (opcodeFetchWaitStates);
	result [0x6E]				= new FZ80::LD_LFromAddressHL (opcodeFetchWaitStates);
	DDInstructions [0xDD6E]		= new FZ80::LD_LFromAddressIndexIX (opcodeFetchWaitStates);
	FDInstructions [0xFD6E]		= new FZ80::LD_LFromAddressIndexIY (opcodeFetchWaitStates);
	result [0x36]				= new FZ80::LD_IndirectHL (opcodeFetchWaitStates);
	result [0x77]				= new FZ80::LD_IndirectHLFromA (opcodeFetchWaitStates);
	result [0x70]				= new FZ80::LD_IndirectHLFromB (opcodeFetchWaitStates);
	result [0x71]				= new FZ80::LD_IndirectHLFromC (opcodeFetchWaitStates);
	result [0x72]				= new FZ80::LD_IndirectHLFromD (opcodeFetchWaitStates);
	result [0x73]				= new FZ80::LD_IndirectHLFromE (opcodeFetchWaitStates);
	result [0x74]				= new FZ80::LD_IndirectHLFromH (opcodeFetchWaitStates);
	result [0x75]				= new FZ80::LD_IndirectHLFromL (opcodeFetchWaitStates);
	result [0x02]				= new FZ80::LD_IndirectBCFromA (opcodeFetchWaitStates);
	result [0x12]				= new FZ80::LD_IndirectDEFromA (opcodeFetchWaitStates);
	DDInstructions [0xDD36]		= new FZ80::LD_IndirectIndexIX (opcodeFetchWaitStates);
	DDInstructions [0xDD77]		= new FZ80::LD_IndirectIndexIXFromA (opcodeFetchWaitStates);
	DDInstructions [0xDD70]		= new FZ80::LD_IndirectIndexIXFromB (opcodeFetchWaitStates);
	DDInstructions [0xDD71]		= new FZ80::LD_IndirectIndexIXFromC (opcodeFetchWaitStates);
	DDInstructions [0xDD72]		= new FZ80::LD_IndirectIndexIXFromD (opcodeFetchWaitStates);
	DDInstructions [0xDD73]		= new FZ80::LD_IndirectIndexIXFromE (opcodeFetchWaitStates);
	DDInstructions [0xDD74]		= new FZ80::LD_IndirectIndexIXFromH (opcodeFetchWaitStates);
	DDInstructions [0xDD75]		= new FZ80::LD_IndirectIndexIXFromL (opcodeFetchWaitStates);
	FDInstructions [0xFD36]		= new FZ80::LD_IndirectIndexIY (opcodeFetchWaitStates);
	FDInstructions [0xFD77]		= new FZ80::LD_IndirectIndexIYFromA (opcodeFetchWaitStates);
	FDInstructions [0xFD70]		= new FZ80::LD_IndirectIndexIYFromB (opcodeFetchWaitStates);
	FDInstructions [0xFD71]		= new FZ80::LD_IndirectIndexIYFromC (opcodeFetchWaitStates);
	FDInstructions [0xFD72]		= new FZ80::LD_IndirectIndexIYFromD (opcodeFetchWaitStates);
	FDInstructions [0xFD73]		= new FZ80::LD_IndirectIndexIYFromE (opcodeFetchWaitStates);
	FDInstructions [0xFD74]		= new FZ80::LD_IndirectIndexIYFromH (opcodeFetchWaitStates);
	FDInstructions [0xFD75]		= new FZ80::LD_IndirectIndexIYFromL (opcodeFetchWaitStates);
	result [0x32]				= new FZ80::LD_AddressFromA (opcodeFetchWaitStates);
	result [0x22]				= new FZ80::LD_AddressFromHL (opcodeFetchWaitStates);
	EDInstructions [0xED63]		= new FZ80::U3LD_AddressFromHL (opcodeFetchWaitStates);				// Undocumented
	DDInstructions [0xDD22]		= new FZ80::LD_AddressFromIX (opcodeFetchWaitStates);
	FDInstructions [0xFD22]		= new FZ80::LD_AddressFromIY (opcodeFetchWaitStates);
	EDInstructions [0xED43]		= new FZ80::LD_AddressFromBC (opcodeFetchWaitStates);
	EDInstructions [0xED53]		= new FZ80::LD_AddressFromDE (opcodeFetchWaitStates);
	EDInstructions [0xED73]		= new FZ80::LD_AddressFromSP (opcodeFetchWaitStates);
	EDInstructions [0xED47]		= new FZ80::LD_IFromA (opcodeFetchWaitStates);
	EDInstructions [0xED4F]		= new FZ80::LD_RFromA (opcodeFetchWaitStates);
	result [0x01]				= new FZ80::LD_BC (opcodeFetchWaitStates);
	EDInstructions [0xED4B]		= new FZ80::LD_BCFromAddress (opcodeFetchWaitStates);
	result [0x11]				= new FZ80::LD_DE (opcodeFetchWaitStates);
	EDInstructions [0xED5B]		= new FZ80::LD_DEFromAddress (opcodeFetchWaitStates);
	result [0x21]				= new FZ80::LD_HL (opcodeFetchWaitStates);
	result [0x2A]				= new FZ80::LD_HLFromAddress (opcodeFetchWaitStates);
	EDInstructions [0xED6B]		= new FZ80::U3LD_HLFromAddress (opcodeFetchWaitStates);				// Undocumented
	DDInstructions [0xDD21]		= new FZ80::LD_IX (opcodeFetchWaitStates);
	DDInstructions [0xDD2A]		= new FZ80::LD_IXFromAddress (opcodeFetchWaitStates);
	DDInstructions [0xDD26]		= new FZ80::LD_IXH (opcodeFetchWaitStates);							// Undocumented
	DDInstructions [0xDD67]		= new FZ80::LD_IXHFromA (opcodeFetchWaitStates);					// Undocumented
	DDInstructions [0xDD60]		= new FZ80::LD_IXHFromB (opcodeFetchWaitStates);					// Undocumented
	DDInstructions [0xDD61]		= new FZ80::LD_IXHFromC (opcodeFetchWaitStates);					// Undocumented
	DDInstructions [0xDD62]		= new FZ80::LD_IXHFromD (opcodeFetchWaitStates);					// Undocumented
	DDInstructions [0xDD63]		= new FZ80::LD_IXHFromE (opcodeFetchWaitStates);					// Undocumented
	DDInstructions [0xDD64]		= new FZ80::LD_IXHFromIXH (opcodeFetchWaitStates);					// Undocumented
	DDInstructions [0xDD65]		= new FZ80::LD_IXHFromIXL (opcodeFetchWaitStates);					// Undocumented
	DDInstructions [0xDD2E]		= new FZ80::LD_IXL (opcodeFetchWaitStates);							// Undocumented
	DDInstructions [0xDD6F]		= new FZ80::LD_IXLFromA (opcodeFetchWaitStates);					// Undocumented
	DDInstructions [0xDD68]		= new FZ80::LD_IXLFromB (opcodeFetchWaitStates);					// Undocumented
	DDInstructions [0xDD69]		= new FZ80::LD_IXLFromC (opcodeFetchWaitStates);					// Undocumented
	DDInstructions [0xDD6A]		= new FZ80::LD_IXLFromD (opcodeFetchWaitStates);					// Undocumented
	DDInstructions [0xDD6B]		= new FZ80::LD_IXLFromE (opcodeFetchWaitStates);					// Undocumented
	DDInstructions [0xDD6C]		= new FZ80::LD_IXLFromIXH (opcodeFetchWaitStates);					// Undocumented
	DDInstructions [0xDD6D]		= new FZ80::LD_IXLFromIXL (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD21]		= new FZ80::LD_IY (opcodeFetchWaitStates);
	FDInstructions [0xFD2A]		= new FZ80::LD_IYFromAddress (opcodeFetchWaitStates);
	FDInstructions [0xFD26]		= new FZ80::LD_IYH (opcodeFetchWaitStates);							// Undocumented
	FDInstructions [0xFD67]		= new FZ80::LD_IYHFromA (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD60]		= new FZ80::LD_IYHFromB (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD61]		= new FZ80::LD_IYHFromC (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD62]		= new FZ80::LD_IYHFromD (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD63]		= new FZ80::LD_IYHFromE (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD64]		= new FZ80::LD_IYHFromIYH (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD65]		= new FZ80::LD_IYHFromIYL (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD2E]		= new FZ80::LD_IYL (opcodeFetchWaitStates);							// Undocumented
	FDInstructions [0xFD6F]		= new FZ80::LD_IYLFromA (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD68]		= new FZ80::LD_IYLFromB (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD69]		= new FZ80::LD_IYLFromC (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD6A]		= new FZ80::LD_IYLFromD (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD6B]		= new FZ80::LD_IYLFromE (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD6C]		= new FZ80::LD_IYLFromIYH (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD6D]		= new FZ80::LD_IYLFromIYL (opcodeFetchWaitStates);					// Undocumented
	result [0x31]				= new FZ80::LD_SP (opcodeFetchWaitStates);
	result [0xF9]				= new FZ80::LD_SPFromHL (opcodeFetchWaitStates);
	DDInstructions [0xDDF9]		= new FZ80::LD_SPFromIX (opcodeFetchWaitStates);
	FDInstructions [0xFDF9]		= new FZ80::LD_SPFromIY (opcodeFetchWaitStates);
	EDInstructions [0xED7B]		= new FZ80::LD_SPFromAddress (opcodeFetchWaitStates);

	// PUSH: Always to stack
	result [0xF5]				= new FZ80::PUSH_AF (opcodeFetchWaitStates);
	result [0xC5]				= new FZ80::PUSH_BC (opcodeFetchWaitStates);
	result [0xD5]				= new FZ80::PUSH_DE (opcodeFetchWaitStates);
	result [0xE5]				= new FZ80::PUSH_HL (opcodeFetchWaitStates);
	DDInstructions [0xDDE5]		= new FZ80::PUSH_IX (opcodeFetchWaitStates);
	FDInstructions [0xFDE5]		= new FZ80::PUSH_IY (opcodeFetchWaitStates);

	// PULL: Always from stack
	result [0xF1]				= new FZ80::POP_AF (opcodeFetchWaitStates);
	result [0xC1]				= new FZ80::POP_BC (opcodeFetchWaitStates);
	result [0xD1]				= new FZ80::POP_DE (opcodeFetchWaitStates);
	result [0xE1]				= new FZ80::POP_HL (opcodeFetchWaitStates);
	DDInstructions [0xDDE1]		= new FZ80::POP_IX (opcodeFetchWaitStates);
	FDInstructions [0xFDE1]		= new FZ80::POP_IY (opcodeFetchWaitStates);

	// Blocks Managing
	result [0x08]				= new FZ80::EX_AF (opcodeFetchWaitStates);
	result [0xEB]				= new FZ80::EX_DEWithHL (opcodeFetchWaitStates);
	result [0xD9]				= new FZ80::EX_X (opcodeFetchWaitStates);
	result [0xE3]				= new FZ80::EX_SPWithHL (opcodeFetchWaitStates);
	DDInstructions [0xDDE3]		= new FZ80::EX_SPWithIX (opcodeFetchWaitStates);
	FDInstructions [0xFDE3]		= new FZ80::EX_SPWithIY (opcodeFetchWaitStates);
	EDInstructions [0xEDA0]		= new FZ80::LDI (opcodeFetchWaitStates);
	EDInstructions [0xEDB0]		= new FZ80::LDIR (opcodeFetchWaitStates);
	EDInstructions [0xEDA8]		= new FZ80::LDD (opcodeFetchWaitStates);
	EDInstructions [0xEDB8]		= new FZ80::LDDR (opcodeFetchWaitStates);
	EDInstructions [0xEDA1]		= new FZ80::CPI (opcodeFetchWaitStates);
	EDInstructions [0xEDB1]		= new FZ80::CPIR (opcodeFetchWaitStates);
	EDInstructions [0xEDA9]		= new FZ80::CPD (opcodeFetchWaitStates);
	EDInstructions [0xEDB9]		= new FZ80::CPDR (opcodeFetchWaitStates);

	// AND: Always with A
	result [0xA7]				= new FZ80::AND_A (opcodeFetchWaitStates);
	DDInstructions [0xDDA7]		= new FZ80::U1AND_A (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFDA7]		= new FZ80::U2AND_A (opcodeFetchWaitStates);						// Undocumented
	result [0xA0]				= new FZ80::AND_B (opcodeFetchWaitStates);
	DDInstructions [0xDDA0]		= new FZ80::U1AND_B (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFDA0]		= new FZ80::U2AND_B (opcodeFetchWaitStates);						// Undocumented
	result [0xA1]				= new FZ80::AND_C (opcodeFetchWaitStates);
	DDInstructions [0xDDA1]		= new FZ80::U1AND_C (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFDA1]		= new FZ80::U2AND_C (opcodeFetchWaitStates);						// Undocumented
	result [0xA2]				= new FZ80::AND_D (opcodeFetchWaitStates);
	DDInstructions [0xDDA2]		= new FZ80::U1AND_D (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFDA2]		= new FZ80::U2AND_D (opcodeFetchWaitStates);						// Undocumented
	result [0xA3]				= new FZ80::AND_E (opcodeFetchWaitStates);
	DDInstructions [0xDDA3]		= new FZ80::U1AND_E (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFDA3]		= new FZ80::U2AND_E (opcodeFetchWaitStates);						// Undocumented
	result [0xA4]				= new FZ80::AND_H (opcodeFetchWaitStates);
	result [0xA5]				= new FZ80::AND_L (opcodeFetchWaitStates);
	result [0xA6]				= new FZ80::AND_IndirectHL (opcodeFetchWaitStates);
	DDInstructions [0xDDA6]		= new FZ80::AND_IndirectIndexIX (opcodeFetchWaitStates);
	FDInstructions [0xFDA6]		= new FZ80::AND_IndirectIndexIY (opcodeFetchWaitStates);
	result [0xE6]				= new FZ80::AND (opcodeFetchWaitStates);
	DDInstructions [0xDDA4]		= new FZ80::AND_IXH (opcodeFetchWaitStates);						// Undocumented
	DDInstructions [0xDDA5]		= new FZ80::AND_IXL (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFDA4]		= new FZ80::AND_IYH (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFDA5]		= new FZ80::AND_IYL (opcodeFetchWaitStates);						// Undocumented

	// OR: Always with A
	result [0xB7]				= new FZ80::OR_A (opcodeFetchWaitStates);
	DDInstructions [0xDDB7]		= new FZ80::U1OR_A (opcodeFetchWaitStates);							// Undocumented
	FDInstructions [0xFDB7]		= new FZ80::U2OR_A (opcodeFetchWaitStates);							// Undocumented
	result [0xB0]				= new FZ80::OR_B (opcodeFetchWaitStates);
	DDInstructions [0xDDB0]		= new FZ80::U1OR_B (opcodeFetchWaitStates);							// Undocumented
	FDInstructions [0xFDB0]		= new FZ80::U2OR_B (opcodeFetchWaitStates);							// Undocumented
	result [0xB1]				= new FZ80::OR_C (opcodeFetchWaitStates);
	DDInstructions [0xDDB1]		= new FZ80::U1OR_C (opcodeFetchWaitStates);							// Undocumented
	FDInstructions [0xFDB1]		= new FZ80::U2OR_C (opcodeFetchWaitStates);							// Undocumented
	result [0xB2]				= new FZ80::OR_D (opcodeFetchWaitStates);
	DDInstructions [0xDDB2]		= new FZ80::U1OR_D (opcodeFetchWaitStates);							// Undocumented
	FDInstructions [0xFDB2]		= new FZ80::U2OR_D (opcodeFetchWaitStates);							// Undocumented
	result [0xB3]				= new FZ80::OR_E (opcodeFetchWaitStates);
	DDInstructions [0xDDB3]		= new FZ80::U1OR_E (opcodeFetchWaitStates);							// Undocumented
	FDInstructions [0xFDB3]		= new FZ80::U2OR_E (opcodeFetchWaitStates);							// Undocumented
	result [0xB4]				= new FZ80::OR_H (opcodeFetchWaitStates);
	result [0xB5]				= new FZ80::OR_L (opcodeFetchWaitStates);
	result [0xB6]				= new FZ80::OR_IndirectHL (opcodeFetchWaitStates);
	DDInstructions [0xDDB6]		= new FZ80::OR_IndirectIndexIX (opcodeFetchWaitStates);
	FDInstructions [0xFDB6]		= new FZ80::OR_IndirectIndexIY (opcodeFetchWaitStates);
	result [0xF6]				= new FZ80::OR (opcodeFetchWaitStates);
	DDInstructions [0xDDB4]		= new FZ80::OR_IXH (opcodeFetchWaitStates);							// Undocumented
	DDInstructions [0xDDB5]		= new FZ80::OR_IXL (opcodeFetchWaitStates);							// Undocumented
	FDInstructions [0xFDB4]		= new FZ80::OR_IYH (opcodeFetchWaitStates);							// Undocumented
	FDInstructions [0xFDB5]		= new FZ80::OR_IYL (opcodeFetchWaitStates);							// Undocumented

	// XOR: Always with A
	result [0xAF]				= new FZ80::XOR_A (opcodeFetchWaitStates);
	DDInstructions [0xDDAF]		= new FZ80::U1XOR_A (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFDAF]		= new FZ80::U2XOR_A (opcodeFetchWaitStates);						// Undocumented
	result [0xA8]				= new FZ80::XOR_B (opcodeFetchWaitStates);
	DDInstructions [0xDDA8]		= new FZ80::U1XOR_B (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFDA8]		= new FZ80::U2XOR_B (opcodeFetchWaitStates);						// Undocumented
	result [0xA9]				= new FZ80::XOR_C (opcodeFetchWaitStates);
	DDInstructions [0xDDA9]		= new FZ80::U1XOR_C (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFDA9]		= new FZ80::U2XOR_C (opcodeFetchWaitStates);						// Undocumented
	result [0xAA]				= new FZ80::XOR_D (opcodeFetchWaitStates);
	DDInstructions [0xDDAA]		= new FZ80::U1XOR_D (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFDAA]		= new FZ80::U2XOR_D (opcodeFetchWaitStates);						// Undocumented
	result [0xAB]				= new FZ80::XOR_E (opcodeFetchWaitStates);
	DDInstructions [0xDDAB]		= new FZ80::U1XOR_E (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFDAB]		= new FZ80::U2XOR_E (opcodeFetchWaitStates);						// Undocumented
	result [0xAC]				= new FZ80::XOR_H (opcodeFetchWaitStates);
	result [0xAD]				= new FZ80::XOR_L (opcodeFetchWaitStates);
	result [0xAE]				= new FZ80::XOR_IndirectHL (opcodeFetchWaitStates);
	DDInstructions [0xDDAE]		= new FZ80::XOR_IndirectIndexIX (opcodeFetchWaitStates);
	FDInstructions [0xFDAE]		= new FZ80::XOR_IndirectIndexIY (opcodeFetchWaitStates);
	result [0xEE]				= new FZ80::XOR (opcodeFetchWaitStates);
	DDInstructions [0xDDAC]		= new FZ80::XOR_IXH (opcodeFetchWaitStates);						// Undocumented
	DDInstructions [0xDDAD]		= new FZ80::XOR_IXL (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFDAC]		= new FZ80::XOR_IYH (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFDAD]		= new FZ80::XOR_IYL (opcodeFetchWaitStates);						// Undocumented

	// ADD without carry
	result [0x87]				= new FZ80::ADD_AWithA (opcodeFetchWaitStates);
	DDInstructions [0xDD87]		= new FZ80::U1ADD_AWithA (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD87]		= new FZ80::U2ADD_AWithA (opcodeFetchWaitStates);					// Undocumented
	result [0x80]				= new FZ80::ADD_AWithB (opcodeFetchWaitStates);
	DDInstructions [0xDD80]		= new FZ80::U1ADD_AWithB (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD80]		= new FZ80::U2ADD_AWithB (opcodeFetchWaitStates);					// Undocumented
	result [0x81]				= new FZ80::ADD_AWithC (opcodeFetchWaitStates);
	DDInstructions [0xDD81]		= new FZ80::U1ADD_AWithC (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD81]		= new FZ80::U2ADD_AWithC (opcodeFetchWaitStates);					// Undocumented
	result [0x82]				= new FZ80::ADD_AWithD (opcodeFetchWaitStates);
	DDInstructions [0xDD82]		= new FZ80::U1ADD_AWithD (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD82]		= new FZ80::U2ADD_AWithD (opcodeFetchWaitStates);					// Undocumented
	result [0x83]				= new FZ80::ADD_AWithE (opcodeFetchWaitStates);
	DDInstructions [0xDD83]		= new FZ80::U1ADD_AWithE (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD83]		= new FZ80::U2ADD_AWithE (opcodeFetchWaitStates);					// Undocumented
	result [0x84]				= new FZ80::ADD_AWithH (opcodeFetchWaitStates);
	result [0x85]				= new FZ80::ADD_AWithL (opcodeFetchWaitStates);
	result [0x86]				= new FZ80::ADD_AWithIndirectHL (opcodeFetchWaitStates);
	DDInstructions [0xDD86]		= new FZ80::ADD_AWithIndirectIndexIX (opcodeFetchWaitStates);
	FDInstructions [0xFD86]		= new FZ80::ADD_AWithIndirectIndexIY (opcodeFetchWaitStates);
	result [0xC6]				= new FZ80::ADD_A (opcodeFetchWaitStates);
	result [0x09]				= new FZ80::ADD_HLWithBC (opcodeFetchWaitStates);
	result [0x19]				= new FZ80::ADD_HLWithDE (opcodeFetchWaitStates);
	result [0x29]				= new FZ80::ADD_HLWithHL (opcodeFetchWaitStates);
	result [0x39]				= new FZ80::ADD_HLWithSP (opcodeFetchWaitStates);
	DDInstructions [0xDD84]		= new FZ80::ADD_AWithIXH (opcodeFetchWaitStates);					// Undocumented
	DDInstructions [0xDD85]		= new FZ80::ADD_AWithIXL (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD84]		= new FZ80::ADD_AWithIYH (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD85]		= new FZ80::ADD_AWithIYL (opcodeFetchWaitStates);					// Undocumented
	DDInstructions [0xDD09]		= new FZ80::ADD_IXWithBC (opcodeFetchWaitStates);
	DDInstructions [0xDD19]		= new FZ80::ADD_IXWithDE (opcodeFetchWaitStates);
	DDInstructions [0xDD29]		= new FZ80::ADD_IXWithIX (opcodeFetchWaitStates);
	DDInstructions [0xDD39]		= new FZ80::ADD_IXWithSP (opcodeFetchWaitStates);
	FDInstructions [0xFD09]		= new FZ80::ADD_IYWithBC (opcodeFetchWaitStates);
	FDInstructions [0xFD19]		= new FZ80::ADD_IYWithDE (opcodeFetchWaitStates);
	FDInstructions [0xFD29]		= new FZ80::ADD_IYWithIY (opcodeFetchWaitStates);
	FDInstructions [0xFD39]		= new FZ80::ADD_IYWithSP (opcodeFetchWaitStates);
	
	// ADC with carry
	result [0x8F]				= new FZ80::ADC_AWithA (opcodeFetchWaitStates);
	DDInstructions [0xDD8F]		= new FZ80::U1ADC_AWithA (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD8F]		= new FZ80::U2ADC_AWithA (opcodeFetchWaitStates);					// Undocumented
	result [0x88]				= new FZ80::ADC_AWithB (opcodeFetchWaitStates);
	DDInstructions [0xDD88]		= new FZ80::U1ADC_AWithB (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD88]		= new FZ80::U2ADC_AWithB (opcodeFetchWaitStates);					// Undocumented
	result [0x89]				= new FZ80::ADC_AWithC (opcodeFetchWaitStates);
	DDInstructions [0xDD89]		= new FZ80::U1ADC_AWithC (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD89]		= new FZ80::U2ADC_AWithC (opcodeFetchWaitStates);					// Undocumented
	result [0x8A]				= new FZ80::ADC_AWithD (opcodeFetchWaitStates);
	DDInstructions [0xDD8A]		= new FZ80::U1ADC_AWithD (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD8A]		= new FZ80::U2ADC_AWithD (opcodeFetchWaitStates);					// Undocumented
	result [0x8B]				= new FZ80::ADC_AWithE (opcodeFetchWaitStates);
	DDInstructions [0xDD8B]		= new FZ80::U1ADC_AWithE (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD8B]		= new FZ80::U2ADC_AWithE (opcodeFetchWaitStates);					// Undocumented
	result [0x8C]				= new FZ80::ADC_AWithH (opcodeFetchWaitStates);
	result [0x8D]				= new FZ80::ADC_AWithL (opcodeFetchWaitStates);
	result [0x8E]				= new FZ80::ADC_AWithIndirectHL (opcodeFetchWaitStates);
	DDInstructions [0xDD8E]		= new FZ80::ADC_AWithIndirectIndexIX (opcodeFetchWaitStates);
	FDInstructions [0xFD8E]		= new FZ80::ADC_AWithIndirectIndexIY (opcodeFetchWaitStates);
	result [0xCE]				= new FZ80::ADC_A (opcodeFetchWaitStates);
	EDInstructions [0xED4A]		= new FZ80::ADC_HLWithBC (opcodeFetchWaitStates);
	EDInstructions [0xED5A]		= new FZ80::ADC_HLWithDE (opcodeFetchWaitStates);
	EDInstructions [0xED6A]		= new FZ80::ADC_HLWithHL (opcodeFetchWaitStates);
	EDInstructions [0xED7A]		= new FZ80::ADC_HLWithSP (opcodeFetchWaitStates);
	DDInstructions [0xDD8C]		= new FZ80::ADC_AWithIXH (opcodeFetchWaitStates);					// Undocumented
	DDInstructions [0xDD8D]		= new FZ80::ADC_AWithIXL (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD8C]		= new FZ80::ADC_AWithIYH (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD8D]		= new FZ80::ADC_AWithIYL (opcodeFetchWaitStates);					// Undocumented

	// SUB without carry
	result [0x97]				= new FZ80::SUB_AWithA (opcodeFetchWaitStates);
	DDInstructions [0xDD97]		= new FZ80::U1SUB_AWithA (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD97]		= new FZ80::U2SUB_AWithA (opcodeFetchWaitStates);					// Undocumented
	result [0x90]				= new FZ80::SUB_AWithB (opcodeFetchWaitStates);
	DDInstructions [0xDD90]		= new FZ80::U1SUB_AWithB (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD90]		= new FZ80::U2SUB_AWithB (opcodeFetchWaitStates);					// Undocumented
	result [0x91]				= new FZ80::SUB_AWithC (opcodeFetchWaitStates);
	DDInstructions [0xDD91]		= new FZ80::U1SUB_AWithC (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD91]		= new FZ80::U2SUB_AWithC (opcodeFetchWaitStates);					// Undocumented
	result [0x92]				= new FZ80::SUB_AWithD (opcodeFetchWaitStates);
	DDInstructions [0xDD92]		= new FZ80::U1SUB_AWithD (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD92]		= new FZ80::U2SUB_AWithD (opcodeFetchWaitStates);					// Undocumented
	result [0x93]				= new FZ80::SUB_AWithE (opcodeFetchWaitStates);
	DDInstructions [0xDD93]		= new FZ80::U1SUB_AWithE (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD93]		= new FZ80::U2SUB_AWithE (opcodeFetchWaitStates);					// Undocumented
	result [0x94]				= new FZ80::SUB_AWithH (opcodeFetchWaitStates);
	result [0x95]				= new FZ80::SUB_AWithL (opcodeFetchWaitStates);
	result [0x96]				= new FZ80::SUB_AWithIndirectHL (opcodeFetchWaitStates);
	DDInstructions [0xDD96]		= new FZ80::SUB_AWithIndirectIndexIX (opcodeFetchWaitStates);
	FDInstructions [0xFD96]		= new FZ80::SUB_AWithIndirectIndexIY (opcodeFetchWaitStates);
	result [0xD6]				= new FZ80::SUB_A (opcodeFetchWaitStates);
	DDInstructions [0xDD94]		= new FZ80::SUB_AWithIXH (opcodeFetchWaitStates);					// Undocumented
	DDInstructions [0xDD95]		= new FZ80::SUB_AWithIXL (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD94]		= new FZ80::SUB_AWithIYH (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD95]		= new FZ80::SUB_AWithIYL (opcodeFetchWaitStates);					// Undocumented
	
	// SBC with carry
	result [0x9F]				= new FZ80::SBC_AWithA (opcodeFetchWaitStates);
	DDInstructions [0xDD9F]		= new FZ80::U1SBC_AWithA (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD9F]		= new FZ80::U2SBC_AWithA (opcodeFetchWaitStates);					// Undocumented
	result [0x98]				= new FZ80::SBC_AWithB (opcodeFetchWaitStates);
	DDInstructions [0xDD98]		= new FZ80::U1SBC_AWithB (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD98]		= new FZ80::U2SBC_AWithB (opcodeFetchWaitStates);					// Undocumented
	result [0x99]				= new FZ80::SBC_AWithC (opcodeFetchWaitStates);
	DDInstructions [0xDD99]		= new FZ80::U1SBC_AWithC (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD99]		= new FZ80::U2SBC_AWithC (opcodeFetchWaitStates);					// Undocumented
	result [0x9A]				= new FZ80::SBC_AWithD (opcodeFetchWaitStates);
	DDInstructions [0xDD9A]		= new FZ80::U1SBC_AWithD (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD9A]		= new FZ80::U2SBC_AWithD (opcodeFetchWaitStates);					// Undocumented
	result [0x9B]				= new FZ80::SBC_AWithE (opcodeFetchWaitStates);
	DDInstructions [0xDD9B]		= new FZ80::U1SBC_AWithE (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD9B]		= new FZ80::U2SBC_AWithE (opcodeFetchWaitStates);					// Undocumented
	result [0x9C]				= new FZ80::SBC_AWithH (opcodeFetchWaitStates);
	result [0x9D]				= new FZ80::SBC_AWithL (opcodeFetchWaitStates);
	result [0x9E]				= new FZ80::SBC_AWithIndirectHL (opcodeFetchWaitStates);
	DDInstructions [0xDD9E]		= new FZ80::SBC_AWithIndirectIndexIX (opcodeFetchWaitStates);
	FDInstructions [0xFD9E]		= new FZ80::SBC_AWithIndirectIndexIY (opcodeFetchWaitStates);
	result [0xDE]				= new FZ80::SBC_A (opcodeFetchWaitStates);
	EDInstructions [0xED42]		= new FZ80::SBC_HLWithBC (opcodeFetchWaitStates);
	EDInstructions [0xED52]		= new FZ80::SBC_HLWithDE (opcodeFetchWaitStates);
	EDInstructions [0xED62]		= new FZ80::SBC_HLWithHL (opcodeFetchWaitStates);
	EDInstructions [0xED72]		= new FZ80::SBC_HLWithSP (opcodeFetchWaitStates);
	DDInstructions [0xDD9C]		= new FZ80::SBC_AWithIXH (opcodeFetchWaitStates);					// Undocumented
	DDInstructions [0xDD9D]		= new FZ80::SBC_AWithIXL (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD9C]		= new FZ80::SBC_AWithIYH (opcodeFetchWaitStates);					// Undocumented
	FDInstructions [0xFD9D]		= new FZ80::SBC_AWithIYL (opcodeFetchWaitStates);					// Undocumented

	// INC
	result [0x3C]				= new FZ80::INC_A (opcodeFetchWaitStates);
	DDInstructions [0xDD3C]		= new FZ80::U1INC_A (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFD3C]		= new FZ80::U2INC_A (opcodeFetchWaitStates);						// Undocumented
	result [0x04]				= new FZ80::INC_B (opcodeFetchWaitStates);
	DDInstructions [0xDD04]		= new FZ80::U1INC_B (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFD04]		= new FZ80::U2INC_B (opcodeFetchWaitStates);						// Undocumented
	result [0x0C]				= new FZ80::INC_C (opcodeFetchWaitStates);
	DDInstructions [0xDD0C]		= new FZ80::U1INC_C (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFD0C]		= new FZ80::U2INC_C (opcodeFetchWaitStates);						// Undocumented
	result [0x14]				= new FZ80::INC_D (opcodeFetchWaitStates);
	DDInstructions [0xDD14]		= new FZ80::U1INC_D (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFD14]		= new FZ80::U2INC_D (opcodeFetchWaitStates);						// Undocumented
	result [0x1C]				= new FZ80::INC_E (opcodeFetchWaitStates);
	DDInstructions [0xDD1C]		= new FZ80::U1INC_E (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFD1C]		= new FZ80::U2INC_E (opcodeFetchWaitStates);						// Undocumented
	result [0x24]				= new FZ80::INC_H (opcodeFetchWaitStates);
	result [0x2C]				= new FZ80::INC_L (opcodeFetchWaitStates);
	result [0x34]				= new FZ80::INC_IndirectHL (opcodeFetchWaitStates);
	DDInstructions [0xDD34]		= new FZ80::INC_IndirectIndexIX (opcodeFetchWaitStates);
	FDInstructions [0xFD34]		= new FZ80::INC_IndirectIndexIY (opcodeFetchWaitStates);
	result [0x03]				= new FZ80::INC_BC (opcodeFetchWaitStates);
	result [0x13]				= new FZ80::INC_DE (opcodeFetchWaitStates);
	result [0x23]				= new FZ80::INC_HL (opcodeFetchWaitStates);
	result [0x33]				= new FZ80::INC_SP (opcodeFetchWaitStates);
	DDInstructions [0xDD23]		= new FZ80::INC_IX (opcodeFetchWaitStates);
	FDInstructions [0xFD23]		= new FZ80::INC_IY (opcodeFetchWaitStates);
	DDInstructions [0xDD24]		= new FZ80::INC_IXH (opcodeFetchWaitStates);						// Undocumented
	DDInstructions [0xDD2C]		= new FZ80::INC_IXL (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFD24]		= new FZ80::INC_IYH (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFD2C]		= new FZ80::INC_IYL (opcodeFetchWaitStates);						// Undocumented

	// DEC
	result [0x3D]				= new FZ80::DEC_A (opcodeFetchWaitStates);
	DDInstructions [0xDD3D]		= new FZ80::U1DEC_A (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFD3D]		= new FZ80::U2DEC_A (opcodeFetchWaitStates);						// Undocumented
	result [0x05]				= new FZ80::DEC_B (opcodeFetchWaitStates);
	DDInstructions [0xDD05]		= new FZ80::U1DEC_B (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFD05]		= new FZ80::U2DEC_B (opcodeFetchWaitStates);						// Undocumented
	result [0x0D]				= new FZ80::DEC_C (opcodeFetchWaitStates);
	DDInstructions [0xDD0D]		= new FZ80::U1DEC_C (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFD0D]		= new FZ80::U2DEC_C (opcodeFetchWaitStates);						// Undocumented
	result [0x15]				= new FZ80::DEC_D (opcodeFetchWaitStates);
	DDInstructions [0xDD15]		= new FZ80::U1DEC_D (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFD15]		= new FZ80::U2DEC_D (opcodeFetchWaitStates);						// Undocumented
	result [0x1D]				= new FZ80::DEC_E (opcodeFetchWaitStates);
	DDInstructions [0xDD1D]		= new FZ80::U1DEC_E (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFD1D]		= new FZ80::U2DEC_E (opcodeFetchWaitStates);						// Undocumented
	result [0x25]				= new FZ80::DEC_H (opcodeFetchWaitStates);
	result [0x2D]				= new FZ80::DEC_L (opcodeFetchWaitStates);
	result [0x35]				= new FZ80::DEC_IndirectHL (opcodeFetchWaitStates);
	DDInstructions [0xDD35]		= new FZ80::DEC_IndirectIndexIX (opcodeFetchWaitStates);
	FDInstructions [0xFD35]		= new FZ80::DEC_IndirectIndexIY (opcodeFetchWaitStates);
	result [0x0B]				= new FZ80::DEC_BC (opcodeFetchWaitStates);
	result [0x1B]				= new FZ80::DEC_DE (opcodeFetchWaitStates);
	result [0x2B]				= new FZ80::DEC_HL (opcodeFetchWaitStates);
	result [0x3B]				= new FZ80::DEC_SP (opcodeFetchWaitStates);
	DDInstructions [0xDD2B]		= new FZ80::DEC_IX (opcodeFetchWaitStates);
	FDInstructions [0xFD2B]		= new FZ80::DEC_IY (opcodeFetchWaitStates);
	DDInstructions [0xDD25]		= new FZ80::DEC_IXH (opcodeFetchWaitStates);						// Undocumented
	DDInstructions [0xDD2D]		= new FZ80::DEC_IXL (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFD25]		= new FZ80::DEC_IYH (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFD2D]		= new FZ80::DEC_IYL (opcodeFetchWaitStates);						// Undocumented

	// CP
	result [0xBF]				= new FZ80::CP_WithA (opcodeFetchWaitStates);
	DDInstructions [0xDDBF]		= new FZ80::U1CP_WithA (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFDBF]		= new FZ80::U2CP_WithA (opcodeFetchWaitStates);						// Undocumented
	result [0xB8]				= new FZ80::CP_WithB (opcodeFetchWaitStates);
	DDInstructions [0xDDB8]		= new FZ80::U1CP_WithB (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFDB8]		= new FZ80::U2CP_WithB (opcodeFetchWaitStates);						// Undocumented
	result [0xB9]				= new FZ80::CP_WithC (opcodeFetchWaitStates);
	DDInstructions [0xDDB9]		= new FZ80::U1CP_WithC (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFDB9]		= new FZ80::U2CP_WithC (opcodeFetchWaitStates);						// Undocumented
	result [0xBA]				= new FZ80::CP_WithD (opcodeFetchWaitStates);
	DDInstructions [0xDDBA]		= new FZ80::U1CP_WithD (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFDBA]		= new FZ80::U2CP_WithD (opcodeFetchWaitStates);						// Undocumented
	result [0xBB]				= new FZ80::CP_WithE (opcodeFetchWaitStates);
	DDInstructions [0xDDBB]		= new FZ80::U1CP_WithE (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFDBB]		= new FZ80::U2CP_WithE (opcodeFetchWaitStates);						// Undocumented
	result [0xBC]				= new FZ80::CP_WithH (opcodeFetchWaitStates);
	result [0xBD]				= new FZ80::CP_WithL (opcodeFetchWaitStates);
	result [0xBE]				= new FZ80::CP_WithIndirectHL (opcodeFetchWaitStates);
	DDInstructions [0xDDBE]		= new FZ80::CP_WithIndirectIndexIX (opcodeFetchWaitStates);
	FDInstructions [0xFDBE]		= new FZ80::CP_WithIndirectIndexIY (opcodeFetchWaitStates);
	result [0xFE]				= new FZ80::CP (opcodeFetchWaitStates);
	DDInstructions [0xDDBC]		= new FZ80::CP_WithIXH (opcodeFetchWaitStates);						// Undocumented
	DDInstructions [0xDDBD]		= new FZ80::CP_WithIXL (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFDBC]		= new FZ80::CP_WithIYH (opcodeFetchWaitStates);						// Undocumented
	FDInstructions [0xFDBD]		= new FZ80::CP_WithIYL (opcodeFetchWaitStates);						// Undocumented

	// Generic Instructions
	result [0x27]				= new FZ80::DAA (opcodeFetchWaitStates);
	result [0x2F]				= new FZ80::CPL (opcodeFetchWaitStates);
	EDInstructions [0xED44]		= new FZ80::NEG (opcodeFetchWaitStates);
	result [0x3F]				= new FZ80::CCF (opcodeFetchWaitStates);
	result [0x37]				= new FZ80::SCF (opcodeFetchWaitStates);
	result [0x00]				= new FZ80::NOP (opcodeFetchWaitStates);
	result [0x76]				= new FZ80::HALT (opcodeFetchWaitStates);
	result [0xF3]				= new FZ80::DI (opcodeFetchWaitStates);
	result [0xFB]				= new FZ80::EI (opcodeFetchWaitStates);
	EDInstructions [0xED46]		= new FZ80::IM_0 (opcodeFetchWaitStates);
	EDInstructions [0xED56]		= new FZ80::IM_1 (opcodeFetchWaitStates);
	EDInstructions [0xED5E]		= new FZ80::IM_2 (opcodeFetchWaitStates);

	// RCL
	result [0x07] = new FZ80::RLC_A (opcodeFetchWaitStates);
	CBInstructions [0xCB07]		= new FZ80::RLC_ASlower (opcodeFetchWaitStates);
	CBInstructions [0xCB00]		= new FZ80::RLC_B (opcodeFetchWaitStates);
	CBInstructions [0xCB01]		= new FZ80::RLC_C (opcodeFetchWaitStates);
	CBInstructions [0xCB02]		= new FZ80::RLC_D (opcodeFetchWaitStates);
	CBInstructions [0xCB03]		= new FZ80::RLC_E (opcodeFetchWaitStates);
	CBInstructions [0xCB04]		= new FZ80::RLC_H (opcodeFetchWaitStates);
	CBInstructions [0xCB05]		= new FZ80::RLC_L (opcodeFetchWaitStates);
	CBInstructions [0xCB06]		= new FZ80::RLC_IndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB06] = new FZ80::RLC_IndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB07] = new FZ80::RLC_IndirectIndexIXCopyA (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB00] = new FZ80::RLC_IndirectIndexIXCopyB (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB01] = new FZ80::RLC_IndirectIndexIXCopyC (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB02] = new FZ80::RLC_IndirectIndexIXCopyD (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB03] = new FZ80::RLC_IndirectIndexIXCopyE (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB04] = new FZ80::RLC_IndirectIndexIXCopyH (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB05] = new FZ80::RLC_IndirectIndexIXCopyL (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB06] = new FZ80::RLC_IndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCB07] = new FZ80::RLC_IndirectIndexIYCopyA (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB00] = new FZ80::RLC_IndirectIndexIYCopyB (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB01] = new FZ80::RLC_IndirectIndexIYCopyC (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB02] = new FZ80::RLC_IndirectIndexIYCopyD (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB03] = new FZ80::RLC_IndirectIndexIYCopyE (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB04] = new FZ80::RLC_IndirectIndexIYCopyH (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB05] = new FZ80::RLC_IndirectIndexIYCopyL (opcodeFetchWaitStates);		// Undocumented

	// RL
	result [0x17] = new FZ80::RL_A (opcodeFetchWaitStates);
	CBInstructions [0xCB17]		= new FZ80::RL_ASlower (opcodeFetchWaitStates);
	CBInstructions [0xCB10]		= new FZ80::RL_B (opcodeFetchWaitStates);
	CBInstructions [0xCB11]		= new FZ80::RL_C (opcodeFetchWaitStates);
	CBInstructions [0xCB12]		= new FZ80::RL_D (opcodeFetchWaitStates);
	CBInstructions [0xCB13]		= new FZ80::RL_E (opcodeFetchWaitStates);
	CBInstructions [0xCB14]		= new FZ80::RL_H (opcodeFetchWaitStates);
	CBInstructions [0xCB15]		= new FZ80::RL_L (opcodeFetchWaitStates);
	CBInstructions [0xCB16]		= new FZ80::RL_IndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB16] = new FZ80::RL_IndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB17] = new FZ80::RL_IndirectIndexIXCopyA (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB10] = new FZ80::RL_IndirectIndexIXCopyB (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB11] = new FZ80::RL_IndirectIndexIXCopyC (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB12] = new FZ80::RL_IndirectIndexIXCopyD (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB13] = new FZ80::RL_IndirectIndexIXCopyE (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB14] = new FZ80::RL_IndirectIndexIXCopyH (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB15] = new FZ80::RL_IndirectIndexIXCopyL (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB16] = new FZ80::RL_IndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCB17] = new FZ80::RL_IndirectIndexIYCopyA (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB10] = new FZ80::RL_IndirectIndexIYCopyB (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB11] = new FZ80::RL_IndirectIndexIYCopyC (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB12] = new FZ80::RL_IndirectIndexIYCopyD (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB13] = new FZ80::RL_IndirectIndexIYCopyE (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB14] = new FZ80::RL_IndirectIndexIYCopyH (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB15] = new FZ80::RL_IndirectIndexIYCopyL (opcodeFetchWaitStates);		// Undocumented

	// RLD
	EDInstructions [0xED6F]		= new FZ80::RLD (opcodeFetchWaitStates);

	// SLA
	CBInstructions [0xCB27]		= new FZ80::SLA_A (opcodeFetchWaitStates);
	CBInstructions [0xCB20]		= new FZ80::SLA_B (opcodeFetchWaitStates);
	CBInstructions [0xCB21]		= new FZ80::SLA_C (opcodeFetchWaitStates);
	CBInstructions [0xCB22]		= new FZ80::SLA_D (opcodeFetchWaitStates);
	CBInstructions [0xCB23]		= new FZ80::SLA_E (opcodeFetchWaitStates);
	CBInstructions [0xCB24]		= new FZ80::SLA_H (opcodeFetchWaitStates);
	CBInstructions [0xCB25]		= new FZ80::SLA_L (opcodeFetchWaitStates);
	CBInstructions [0xCB26]		= new FZ80::SLA_IndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB26] = new FZ80::SLA_IndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB27] = new FZ80::SLA_IndirectIndexIXCopyA (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB20] = new FZ80::SLA_IndirectIndexIXCopyB (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB21] = new FZ80::SLA_IndirectIndexIXCopyC (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB22] = new FZ80::SLA_IndirectIndexIXCopyD (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB23] = new FZ80::SLA_IndirectIndexIXCopyE (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB24] = new FZ80::SLA_IndirectIndexIXCopyH (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB25] = new FZ80::SLA_IndirectIndexIXCopyL (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB26] = new FZ80::SLA_IndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCB27] = new FZ80::SLA_IndirectIndexIYCopyA (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB20] = new FZ80::SLA_IndirectIndexIYCopyB (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB21] = new FZ80::SLA_IndirectIndexIYCopyC (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB22] = new FZ80::SLA_IndirectIndexIYCopyD (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB23] = new FZ80::SLA_IndirectIndexIYCopyE (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB24] = new FZ80::SLA_IndirectIndexIYCopyH (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB25] = new FZ80::SLA_IndirectIndexIYCopyL (opcodeFetchWaitStates);		// Undocumented

	// SLL
	CBInstructions [0xCB37]		= new FZ80::SLL_A (opcodeFetchWaitStates);
	CBInstructions [0xCB30]		= new FZ80::SLL_B (opcodeFetchWaitStates);
	CBInstructions [0xCB31]		= new FZ80::SLL_C (opcodeFetchWaitStates);
	CBInstructions [0xCB32]		= new FZ80::SLL_D (opcodeFetchWaitStates);
	CBInstructions [0xCB33]		= new FZ80::SLL_E (opcodeFetchWaitStates);
	CBInstructions [0xCB34]		= new FZ80::SLL_H (opcodeFetchWaitStates);
	CBInstructions [0xCB35]		= new FZ80::SLL_L (opcodeFetchWaitStates);
	CBInstructions [0xCB36]		= new FZ80::SLL_IndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB36] = new FZ80::SLL_IndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB37] = new FZ80::SLL_IndirectIndexIXCopyA (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB30] = new FZ80::SLL_IndirectIndexIXCopyB (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB31] = new FZ80::SLL_IndirectIndexIXCopyC (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB32] = new FZ80::SLL_IndirectIndexIXCopyD (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB33] = new FZ80::SLL_IndirectIndexIXCopyE (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB34] = new FZ80::SLL_IndirectIndexIXCopyH (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB35] = new FZ80::SLL_IndirectIndexIXCopyL (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB36] = new FZ80::SLL_IndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCB37] = new FZ80::SLL_IndirectIndexIYCopyA (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB30] = new FZ80::SLL_IndirectIndexIYCopyB (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB31] = new FZ80::SLL_IndirectIndexIYCopyC (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB32] = new FZ80::SLL_IndirectIndexIYCopyD (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB33] = new FZ80::SLL_IndirectIndexIYCopyE (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB34] = new FZ80::SLL_IndirectIndexIYCopyH (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB35] = new FZ80::SLL_IndirectIndexIYCopyL (opcodeFetchWaitStates);		// Undocumented

	// RRC
	result [0x0F]				= new FZ80::RRC_A (opcodeFetchWaitStates);
	CBInstructions [0xCB0F]		= new FZ80::RRC_ASlower (opcodeFetchWaitStates);
	CBInstructions [0xCB08]		= new FZ80::RRC_B (opcodeFetchWaitStates);
	CBInstructions [0xCB09]		= new FZ80::RRC_C (opcodeFetchWaitStates);
	CBInstructions [0xCB0A]		= new FZ80::RRC_D (opcodeFetchWaitStates);
	CBInstructions [0xCB0B]		= new FZ80::RRC_E (opcodeFetchWaitStates);
	CBInstructions [0xCB0C]		= new FZ80::RRC_H (opcodeFetchWaitStates);
	CBInstructions [0xCB0D]		= new FZ80::RRC_L (opcodeFetchWaitStates);
	CBInstructions [0xCB0E]		= new FZ80::RRC_IndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB0E] = new FZ80::RRC_IndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB0F] = new FZ80::RRC_IndirectIndexIXCopyA (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB08] = new FZ80::RRC_IndirectIndexIXCopyB (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB09] = new FZ80::RRC_IndirectIndexIXCopyC (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB0A] = new FZ80::RRC_IndirectIndexIXCopyD (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB0B] = new FZ80::RRC_IndirectIndexIXCopyE (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB0C] = new FZ80::RRC_IndirectIndexIXCopyH (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB0D] = new FZ80::RRC_IndirectIndexIXCopyL (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB0E] = new FZ80::RRC_IndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCB0F] = new FZ80::RRC_IndirectIndexIYCopyA (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB08] = new FZ80::RRC_IndirectIndexIYCopyB (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB09] = new FZ80::RRC_IndirectIndexIYCopyC (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB0A] = new FZ80::RRC_IndirectIndexIYCopyD (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB0B] = new FZ80::RRC_IndirectIndexIYCopyE (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB0C] = new FZ80::RRC_IndirectIndexIYCopyH (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB0D] = new FZ80::RRC_IndirectIndexIYCopyL (opcodeFetchWaitStates);		// Undocumented

	// RR
	result [0x1F]				= new FZ80::RR_A (opcodeFetchWaitStates);
	CBInstructions [0xCB1F]		= new FZ80::RR_ASlower (opcodeFetchWaitStates);
	CBInstructions [0xCB18]		= new FZ80::RR_B (opcodeFetchWaitStates);
	CBInstructions [0xCB19]		= new FZ80::RR_C (opcodeFetchWaitStates);
	CBInstructions [0xCB1A]		= new FZ80::RR_D (opcodeFetchWaitStates);
	CBInstructions [0xCB1B]		= new FZ80::RR_E (opcodeFetchWaitStates);
	CBInstructions [0xCB1C]		= new FZ80::RR_H (opcodeFetchWaitStates);
	CBInstructions [0xCB1D]		= new FZ80::RR_L (opcodeFetchWaitStates);
	CBInstructions [0xCB1E]		= new FZ80::RR_IndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB1E] = new FZ80::RR_IndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB1F] = new FZ80::RR_IndirectIndexIXCopyA (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB18] = new FZ80::RR_IndirectIndexIXCopyB (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB19] = new FZ80::RR_IndirectIndexIXCopyC (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB1A] = new FZ80::RR_IndirectIndexIXCopyD (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB1B] = new FZ80::RR_IndirectIndexIXCopyE (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB1C] = new FZ80::RR_IndirectIndexIXCopyH (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB1D] = new FZ80::RR_IndirectIndexIXCopyL (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB1E] = new FZ80::RR_IndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCB1F] = new FZ80::RR_IndirectIndexIYCopyA (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB18] = new FZ80::RR_IndirectIndexIYCopyB (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB19] = new FZ80::RR_IndirectIndexIYCopyC (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB1A] = new FZ80::RR_IndirectIndexIYCopyD (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB1B] = new FZ80::RR_IndirectIndexIYCopyE (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB1C] = new FZ80::RR_IndirectIndexIYCopyH (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB1D] = new FZ80::RR_IndirectIndexIYCopyL (opcodeFetchWaitStates);		// Undocumented

	// RRD
	EDInstructions [0xED67]		= new FZ80::RRD (opcodeFetchWaitStates);

	// SRA
	CBInstructions [0xCB2F]		= new FZ80::SRA_A (opcodeFetchWaitStates);
	CBInstructions [0xCB28]		= new FZ80::SRA_B (opcodeFetchWaitStates);
	CBInstructions [0xCB29]		= new FZ80::SRA_C (opcodeFetchWaitStates);
	CBInstructions [0xCB2A]		= new FZ80::SRA_D (opcodeFetchWaitStates);
	CBInstructions [0xCB2B]		= new FZ80::SRA_E (opcodeFetchWaitStates);
	CBInstructions [0xCB2C]		= new FZ80::SRA_H (opcodeFetchWaitStates);
	CBInstructions [0xCB2D]		= new FZ80::SRA_L (opcodeFetchWaitStates);
	CBInstructions [0xCB2E]		= new FZ80::SRA_IndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB2E] = new FZ80::SRA_IndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB2F] = new FZ80::SRA_IndirectIndexIXCopyA (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB28] = new FZ80::SRA_IndirectIndexIXCopyB (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB29] = new FZ80::SRA_IndirectIndexIXCopyC (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB2A] = new FZ80::SRA_IndirectIndexIXCopyD (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB2B] = new FZ80::SRA_IndirectIndexIXCopyE (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB2C] = new FZ80::SRA_IndirectIndexIXCopyH (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB2D] = new FZ80::SRA_IndirectIndexIXCopyL (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB2E] = new FZ80::SRA_IndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCB2F] = new FZ80::SRA_IndirectIndexIYCopyA (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB28] = new FZ80::SRA_IndirectIndexIYCopyB (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB29] = new FZ80::SRA_IndirectIndexIYCopyC (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB2A] = new FZ80::SRA_IndirectIndexIYCopyD (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB2B] = new FZ80::SRA_IndirectIndexIYCopyE (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB2C] = new FZ80::SRA_IndirectIndexIYCopyH (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB2D] = new FZ80::SRA_IndirectIndexIYCopyL (opcodeFetchWaitStates);		// Undocumented

	// SRL
	CBInstructions [0xCB3F]		= new FZ80::SRL_A (opcodeFetchWaitStates);
	CBInstructions [0xCB38]		= new FZ80::SRL_B (opcodeFetchWaitStates);
	CBInstructions [0xCB39]		= new FZ80::SRL_C (opcodeFetchWaitStates);
	CBInstructions [0xCB3A]		= new FZ80::SRL_D (opcodeFetchWaitStates);
	CBInstructions [0xCB3B]		= new FZ80::SRL_E (opcodeFetchWaitStates);
	CBInstructions [0xCB3C]		= new FZ80::SRL_H (opcodeFetchWaitStates);
	CBInstructions [0xCB3D]		= new FZ80::SRL_L (opcodeFetchWaitStates);
	CBInstructions [0xCB3E]		= new FZ80::SRL_IndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB3E] = new FZ80::SRL_IndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB3F] = new FZ80::SRL_IndirectIndexIXCopyA (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB38] = new FZ80::SRL_IndirectIndexIXCopyB (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB39] = new FZ80::SRL_IndirectIndexIXCopyC (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB3A] = new FZ80::SRL_IndirectIndexIXCopyD (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB3B] = new FZ80::SRL_IndirectIndexIXCopyE (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB3C] = new FZ80::SRL_IndirectIndexIXCopyH (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB3D] = new FZ80::SRL_IndirectIndexIXCopyL (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB3E] = new FZ80::SRL_IndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCB3F] = new FZ80::SRL_IndirectIndexIYCopyA (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB38] = new FZ80::SRL_IndirectIndexIYCopyB (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB39] = new FZ80::SRL_IndirectIndexIYCopyC (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB3A] = new FZ80::SRL_IndirectIndexIYCopyD (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB3B] = new FZ80::SRL_IndirectIndexIYCopyE (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB3C] = new FZ80::SRL_IndirectIndexIYCopyH (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB3D] = new FZ80::SRL_IndirectIndexIYCopyL (opcodeFetchWaitStates);		// Undocumented

	// BIT
	CBInstructions [0xCB47]		= new FZ80::BIT_0WithA (opcodeFetchWaitStates);
	CBInstructions [0xCB40]		= new FZ80::BIT_0WithB (opcodeFetchWaitStates);
	CBInstructions [0xCB41]		= new FZ80::BIT_0WithC (opcodeFetchWaitStates);
	CBInstructions [0xCB42]		= new FZ80::BIT_0WithD (opcodeFetchWaitStates);
	CBInstructions [0xCB43]		= new FZ80::BIT_0WithE (opcodeFetchWaitStates);
	CBInstructions [0xCB44]		= new FZ80::BIT_0WithH (opcodeFetchWaitStates);
	CBInstructions [0xCB45]		= new FZ80::BIT_0WithL (opcodeFetchWaitStates);
	CBInstructions [0xCB46]		= new FZ80::BIT_0WithIndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB46] = new FZ80::BIT_0WithIndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB40] = new FZ80::U1BIT_0WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB41] = new FZ80::U2BIT_0WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB42] = new FZ80::U3BIT_0WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB43] = new FZ80::U4BIT_0WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB44] = new FZ80::U5BIT_0WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB45] = new FZ80::U6BIT_0WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB47] = new FZ80::U7BIT_0WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB46] = new FZ80::BIT_0WithIndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCB40] = new FZ80::U1BIT_0WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB41] = new FZ80::U2BIT_0WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB42] = new FZ80::U3BIT_0WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB43] = new FZ80::U4BIT_0WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB44] = new FZ80::U5BIT_0WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB45] = new FZ80::U6BIT_0WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB47] = new FZ80::U7BIT_0WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	CBInstructions [0xCB4F]		= new FZ80::BIT_1WithA (opcodeFetchWaitStates);
	CBInstructions [0xCB48]		= new FZ80::BIT_1WithB (opcodeFetchWaitStates);
	CBInstructions [0xCB49]		= new FZ80::BIT_1WithC (opcodeFetchWaitStates);
	CBInstructions [0xCB4A]		= new FZ80::BIT_1WithD (opcodeFetchWaitStates);
	CBInstructions [0xCB4B]		= new FZ80::BIT_1WithE (opcodeFetchWaitStates);
	CBInstructions [0xCB4C]		= new FZ80::BIT_1WithH (opcodeFetchWaitStates);
	CBInstructions [0xCB4D]		= new FZ80::BIT_1WithL (opcodeFetchWaitStates);
	CBInstructions [0xCB4E]		= new FZ80::BIT_1WithIndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB4E] = new FZ80::BIT_1WithIndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB48] = new FZ80::U1BIT_1WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB49] = new FZ80::U2BIT_1WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB4A] = new FZ80::U3BIT_1WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB4B] = new FZ80::U4BIT_1WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB4C] = new FZ80::U5BIT_1WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB4D] = new FZ80::U6BIT_1WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB4F] = new FZ80::U7BIT_1WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB4E] = new FZ80::BIT_1WithIndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCB48] = new FZ80::U1BIT_1WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB49] = new FZ80::U2BIT_1WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB4A] = new FZ80::U3BIT_1WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB4B] = new FZ80::U4BIT_1WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB4C] = new FZ80::U5BIT_1WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB4D] = new FZ80::U6BIT_1WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB4F] = new FZ80::U7BIT_1WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	CBInstructions [0xCB57]		= new FZ80::BIT_2WithA (opcodeFetchWaitStates);
	CBInstructions [0xCB50]		= new FZ80::BIT_2WithB (opcodeFetchWaitStates);
	CBInstructions [0xCB51]		= new FZ80::BIT_2WithC (opcodeFetchWaitStates);
	CBInstructions [0xCB52]		= new FZ80::BIT_2WithD (opcodeFetchWaitStates);
	CBInstructions [0xCB53]		= new FZ80::BIT_2WithE (opcodeFetchWaitStates);
	CBInstructions [0xCB54]		= new FZ80::BIT_2WithH (opcodeFetchWaitStates);
	CBInstructions [0xCB55]		= new FZ80::BIT_2WithL (opcodeFetchWaitStates);
	CBInstructions [0xCB56]		= new FZ80::BIT_2WithIndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB56] = new FZ80::BIT_2WithIndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB50] = new FZ80::U1BIT_2WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB51] = new FZ80::U2BIT_2WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB52] = new FZ80::U3BIT_2WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB53] = new FZ80::U4BIT_2WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB54] = new FZ80::U5BIT_2WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB55] = new FZ80::U6BIT_2WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB57] = new FZ80::U7BIT_2WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB56] = new FZ80::BIT_2WithIndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCB50] = new FZ80::U1BIT_2WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB51] = new FZ80::U2BIT_2WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB52] = new FZ80::U3BIT_2WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB53] = new FZ80::U4BIT_2WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB54] = new FZ80::U5BIT_2WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB55] = new FZ80::U6BIT_2WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB57] = new FZ80::U7BIT_2WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	CBInstructions [0xCB5F]		= new FZ80::BIT_3WithA (opcodeFetchWaitStates);
	CBInstructions [0xCB58]		= new FZ80::BIT_3WithB (opcodeFetchWaitStates);
	CBInstructions [0xCB59]		= new FZ80::BIT_3WithC (opcodeFetchWaitStates);
	CBInstructions [0xCB5A]		= new FZ80::BIT_3WithD (opcodeFetchWaitStates);
	CBInstructions [0xCB5B]		= new FZ80::BIT_3WithE (opcodeFetchWaitStates);
	CBInstructions [0xCB5C]		= new FZ80::BIT_3WithH (opcodeFetchWaitStates);
	CBInstructions [0xCB5D]		= new FZ80::BIT_3WithL (opcodeFetchWaitStates);
	CBInstructions [0xCB5E]		= new FZ80::BIT_3WithIndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB5E] = new FZ80::BIT_3WithIndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB58] = new FZ80::U1BIT_3WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB59] = new FZ80::U2BIT_3WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB5A] = new FZ80::U3BIT_3WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB5B] = new FZ80::U4BIT_3WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB5C] = new FZ80::U5BIT_3WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB5D] = new FZ80::U6BIT_3WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB5F] = new FZ80::U7BIT_3WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB5E] = new FZ80::BIT_3WithIndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCB58] = new FZ80::U1BIT_3WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB59] = new FZ80::U2BIT_3WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB5A] = new FZ80::U3BIT_3WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB5B] = new FZ80::U4BIT_3WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB5C] = new FZ80::U5BIT_3WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB5D] = new FZ80::U6BIT_3WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB5F] = new FZ80::U7BIT_3WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	CBInstructions [0xCB67]		= new FZ80::BIT_4WithA (opcodeFetchWaitStates);
	CBInstructions [0xCB60]		= new FZ80::BIT_4WithB (opcodeFetchWaitStates);
	CBInstructions [0xCB61]		= new FZ80::BIT_4WithC (opcodeFetchWaitStates);
	CBInstructions [0xCB62]		= new FZ80::BIT_4WithD (opcodeFetchWaitStates);
	CBInstructions [0xCB63]		= new FZ80::BIT_4WithE (opcodeFetchWaitStates);
	CBInstructions [0xCB64]		= new FZ80::BIT_4WithH (opcodeFetchWaitStates);
	CBInstructions [0xCB65]		= new FZ80::BIT_4WithL (opcodeFetchWaitStates);
	CBInstructions [0xCB66]		= new FZ80::BIT_4WithIndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB66] = new FZ80::BIT_4WithIndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB60] = new FZ80::U1BIT_4WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB61] = new FZ80::U2BIT_4WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB62] = new FZ80::U3BIT_4WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB63] = new FZ80::U4BIT_4WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB64] = new FZ80::U5BIT_4WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB65] = new FZ80::U6BIT_4WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB67] = new FZ80::U7BIT_4WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB66] = new FZ80::BIT_4WithIndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCB60] = new FZ80::U1BIT_4WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB61] = new FZ80::U2BIT_4WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB62] = new FZ80::U3BIT_4WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB63] = new FZ80::U4BIT_4WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB64] = new FZ80::U5BIT_4WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB65] = new FZ80::U6BIT_4WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB67] = new FZ80::U7BIT_4WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	CBInstructions [0xCB6F]		= new FZ80::BIT_5WithA (opcodeFetchWaitStates);
	CBInstructions [0xCB68]		= new FZ80::BIT_5WithB (opcodeFetchWaitStates);
	CBInstructions [0xCB69]		= new FZ80::BIT_5WithC (opcodeFetchWaitStates);
	CBInstructions [0xCB6A]		= new FZ80::BIT_5WithD (opcodeFetchWaitStates);
	CBInstructions [0xCB6B]		= new FZ80::BIT_5WithE (opcodeFetchWaitStates);
	CBInstructions [0xCB6C]		= new FZ80::BIT_5WithH (opcodeFetchWaitStates);
	CBInstructions [0xCB6D]		= new FZ80::BIT_5WithL (opcodeFetchWaitStates);
	CBInstructions [0xCB6E]		= new FZ80::BIT_5WithIndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB6E] = new FZ80::BIT_5WithIndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB68] = new FZ80::U1BIT_5WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB69] = new FZ80::U2BIT_5WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB6A] = new FZ80::U3BIT_5WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB6B] = new FZ80::U4BIT_5WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB6C] = new FZ80::U5BIT_5WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB6D] = new FZ80::U6BIT_5WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB6F] = new FZ80::U7BIT_5WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB6E] = new FZ80::BIT_5WithIndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCB68] = new FZ80::U1BIT_5WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB69] = new FZ80::U2BIT_5WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB6A] = new FZ80::U3BIT_5WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB6B] = new FZ80::U4BIT_5WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB6C] = new FZ80::U5BIT_5WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB6D] = new FZ80::U6BIT_5WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB6F] = new FZ80::U7BIT_5WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	CBInstructions [0xCB77]		= new FZ80::BIT_6WithA (opcodeFetchWaitStates);
	CBInstructions [0xCB70]		= new FZ80::BIT_6WithB (opcodeFetchWaitStates);
	CBInstructions [0xCB71]		= new FZ80::BIT_6WithC (opcodeFetchWaitStates);
	CBInstructions [0xCB72]		= new FZ80::BIT_6WithD (opcodeFetchWaitStates);
	CBInstructions [0xCB73]		= new FZ80::BIT_6WithE (opcodeFetchWaitStates);
	CBInstructions [0xCB74]		= new FZ80::BIT_6WithH (opcodeFetchWaitStates);
	CBInstructions [0xCB75]		= new FZ80::BIT_6WithL (opcodeFetchWaitStates);
	CBInstructions [0xCB76]		= new FZ80::BIT_6WithIndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB76] = new FZ80::BIT_6WithIndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB70] = new FZ80::U1BIT_6WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB71] = new FZ80::U2BIT_6WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB72] = new FZ80::U3BIT_6WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB73] = new FZ80::U4BIT_6WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB74] = new FZ80::U5BIT_6WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB75] = new FZ80::U6BIT_6WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB77] = new FZ80::U7BIT_6WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB76] = new FZ80::BIT_6WithIndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCB70] = new FZ80::U1BIT_6WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB71] = new FZ80::U2BIT_6WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB72] = new FZ80::U3BIT_6WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB73] = new FZ80::U4BIT_6WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB74] = new FZ80::U5BIT_6WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB75] = new FZ80::U6BIT_6WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB77] = new FZ80::U7BIT_6WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	CBInstructions [0xCB7F]		= new FZ80::BIT_7WithA (opcodeFetchWaitStates);
	CBInstructions [0xCB78]		= new FZ80::BIT_7WithB (opcodeFetchWaitStates);
	CBInstructions [0xCB79]		= new FZ80::BIT_7WithC (opcodeFetchWaitStates);
	CBInstructions [0xCB7A]		= new FZ80::BIT_7WithD (opcodeFetchWaitStates);
	CBInstructions [0xCB7B]		= new FZ80::BIT_7WithE (opcodeFetchWaitStates);
	CBInstructions [0xCB7C]		= new FZ80::BIT_7WithH (opcodeFetchWaitStates);
	CBInstructions [0xCB7D]		= new FZ80::BIT_7WithL (opcodeFetchWaitStates);
	CBInstructions [0xCB7E]		= new FZ80::BIT_7WithIndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB7E] = new FZ80::BIT_7WithIndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB78] = new FZ80::U1BIT_7WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB79] = new FZ80::U2BIT_7WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB7A] = new FZ80::U3BIT_7WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB7B] = new FZ80::U4BIT_7WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB7C] = new FZ80::U5BIT_7WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB7D] = new FZ80::U6BIT_7WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	DDCBInstructions [0xDDCB7F] = new FZ80::U7BIT_7WithIndirectIndexIX (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB7E] = new FZ80::BIT_7WithIndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCB78] = new FZ80::U1BIT_7WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB79] = new FZ80::U2BIT_7WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB7A] = new FZ80::U3BIT_7WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB7B] = new FZ80::U4BIT_7WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB7C] = new FZ80::U5BIT_7WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB7D] = new FZ80::U6BIT_7WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented
	FDCBInstructions [0xFDCB7F] = new FZ80::U7BIT_7WithIndirectIndexIY (opcodeFetchWaitStates);		// Undocumented

	// SET
	CBInstructions [0xCBC7]		= new FZ80::SET_0WithA (opcodeFetchWaitStates);
	CBInstructions [0xCBC0]		= new FZ80::SET_0WithB (opcodeFetchWaitStates);
	CBInstructions [0xCBC1]		= new FZ80::SET_0WithC (opcodeFetchWaitStates);
	CBInstructions [0xCBC2]		= new FZ80::SET_0WithD (opcodeFetchWaitStates);
	CBInstructions [0xCBC3]		= new FZ80::SET_0WithE (opcodeFetchWaitStates);
	CBInstructions [0xCBC4]		= new FZ80::SET_0WithH (opcodeFetchWaitStates);
	CBInstructions [0xCBC5]		= new FZ80::SET_0WithL (opcodeFetchWaitStates);
	CBInstructions [0xCBC6]		= new FZ80::SET_0WithIndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCBC6] = new FZ80::SET_0WithIndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCBC7] = new FZ80::SET_0WithIndirectIndexIXCopyA (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBC0] = new FZ80::SET_0WithIndirectIndexIXCopyB (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBC1] = new FZ80::SET_0WithIndirectIndexIXCopyC (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBC2] = new FZ80::SET_0WithIndirectIndexIXCopyD (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBC3] = new FZ80::SET_0WithIndirectIndexIXCopyE (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBC4] = new FZ80::SET_0WithIndirectIndexIXCopyH (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBC5] = new FZ80::SET_0WithIndirectIndexIXCopyL (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBC6] = new FZ80::SET_0WithIndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCBC7] = new FZ80::SET_0WithIndirectIndexIYCopyA (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBC0] = new FZ80::SET_0WithIndirectIndexIYCopyB (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBC1] = new FZ80::SET_0WithIndirectIndexIYCopyC (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBC2] = new FZ80::SET_0WithIndirectIndexIYCopyD (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBC3] = new FZ80::SET_0WithIndirectIndexIYCopyE (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBC4] = new FZ80::SET_0WithIndirectIndexIYCopyH (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBC5] = new FZ80::SET_0WithIndirectIndexIYCopyL (opcodeFetchWaitStates);	// Undocumented
	CBInstructions [0xCBCF]		= new FZ80::SET_1WithA (opcodeFetchWaitStates);
	CBInstructions [0xCBC8]		= new FZ80::SET_1WithB (opcodeFetchWaitStates);
	CBInstructions [0xCBC9]		= new FZ80::SET_1WithC (opcodeFetchWaitStates);
	CBInstructions [0xCBCA]		= new FZ80::SET_1WithD (opcodeFetchWaitStates);
	CBInstructions [0xCBCB]		= new FZ80::SET_1WithE (opcodeFetchWaitStates);
	CBInstructions [0xCBCC]		= new FZ80::SET_1WithH (opcodeFetchWaitStates);
	CBInstructions [0xCBCD]		= new FZ80::SET_1WithL (opcodeFetchWaitStates);
	CBInstructions [0xCBCE]		= new FZ80::SET_1WithIndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCBCE] = new FZ80::SET_1WithIndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCBCF] = new FZ80::SET_1WithIndirectIndexIXCopyA (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBC8] = new FZ80::SET_1WithIndirectIndexIXCopyB (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBC9] = new FZ80::SET_1WithIndirectIndexIXCopyC (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBCA] = new FZ80::SET_1WithIndirectIndexIXCopyD (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBCB] = new FZ80::SET_1WithIndirectIndexIXCopyE (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBCC] = new FZ80::SET_1WithIndirectIndexIXCopyH (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBCD] = new FZ80::SET_1WithIndirectIndexIXCopyL (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBCE] = new FZ80::SET_1WithIndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCBCF] = new FZ80::SET_1WithIndirectIndexIYCopyA (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBC8] = new FZ80::SET_1WithIndirectIndexIYCopyB (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBC9] = new FZ80::SET_1WithIndirectIndexIYCopyC (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBCA] = new FZ80::SET_1WithIndirectIndexIYCopyD (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBCB] = new FZ80::SET_1WithIndirectIndexIYCopyE (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBCC] = new FZ80::SET_1WithIndirectIndexIYCopyH (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBCD] = new FZ80::SET_1WithIndirectIndexIYCopyL (opcodeFetchWaitStates);	// Undocumented
	CBInstructions [0xCBD7]		= new FZ80::SET_2WithA (opcodeFetchWaitStates);
	CBInstructions [0xCBD0]		= new FZ80::SET_2WithB (opcodeFetchWaitStates);
	CBInstructions [0xCBD1]		= new FZ80::SET_2WithC (opcodeFetchWaitStates);
	CBInstructions [0xCBD2]		= new FZ80::SET_2WithD (opcodeFetchWaitStates);
	CBInstructions [0xCBD3]		= new FZ80::SET_2WithE (opcodeFetchWaitStates);
	CBInstructions [0xCBD4]		= new FZ80::SET_2WithH (opcodeFetchWaitStates);
	CBInstructions [0xCBD5]		= new FZ80::SET_2WithL (opcodeFetchWaitStates);
	CBInstructions [0xCBD6]		= new FZ80::SET_2WithIndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCBD6] = new FZ80::SET_2WithIndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCBD7] = new FZ80::SET_2WithIndirectIndexIXCopyA (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBD0] = new FZ80::SET_2WithIndirectIndexIXCopyB (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBD1] = new FZ80::SET_2WithIndirectIndexIXCopyC (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBD2] = new FZ80::SET_2WithIndirectIndexIXCopyD (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBD3] = new FZ80::SET_2WithIndirectIndexIXCopyE (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBD4] = new FZ80::SET_2WithIndirectIndexIXCopyH (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBD5] = new FZ80::SET_2WithIndirectIndexIXCopyL (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBD6] = new FZ80::SET_2WithIndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCBD7] = new FZ80::SET_2WithIndirectIndexIYCopyA (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBD0] = new FZ80::SET_2WithIndirectIndexIYCopyB (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBD1] = new FZ80::SET_2WithIndirectIndexIYCopyC (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBD2] = new FZ80::SET_2WithIndirectIndexIYCopyD (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBD3] = new FZ80::SET_2WithIndirectIndexIYCopyE (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBD4] = new FZ80::SET_2WithIndirectIndexIYCopyH (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBD5] = new FZ80::SET_2WithIndirectIndexIYCopyL (opcodeFetchWaitStates);	// Undocumented
	CBInstructions [0xCBDF]		= new FZ80::SET_3WithA (opcodeFetchWaitStates);
	CBInstructions [0xCBD8]		= new FZ80::SET_3WithB (opcodeFetchWaitStates);
	CBInstructions [0xCBD9]		= new FZ80::SET_3WithC (opcodeFetchWaitStates);
	CBInstructions [0xCBDA]		= new FZ80::SET_3WithD (opcodeFetchWaitStates);
	CBInstructions [0xCBDB]		= new FZ80::SET_3WithE (opcodeFetchWaitStates);
	CBInstructions [0xCBDC]		= new FZ80::SET_3WithH (opcodeFetchWaitStates);
	CBInstructions [0xCBDD]		= new FZ80::SET_3WithL (opcodeFetchWaitStates);
	CBInstructions [0xCBDE]		= new FZ80::SET_3WithIndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCBDE] = new FZ80::SET_3WithIndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCBDF] = new FZ80::SET_3WithIndirectIndexIXCopyA (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBD8] = new FZ80::SET_3WithIndirectIndexIXCopyB (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBD9] = new FZ80::SET_3WithIndirectIndexIXCopyC (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBDA] = new FZ80::SET_3WithIndirectIndexIXCopyD (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBDB] = new FZ80::SET_3WithIndirectIndexIXCopyE (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBDC] = new FZ80::SET_3WithIndirectIndexIXCopyH (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBDD] = new FZ80::SET_3WithIndirectIndexIXCopyL (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBDE] = new FZ80::SET_3WithIndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCBDF] = new FZ80::SET_3WithIndirectIndexIYCopyA (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBD8] = new FZ80::SET_3WithIndirectIndexIYCopyB (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBD9] = new FZ80::SET_3WithIndirectIndexIYCopyC (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBDA] = new FZ80::SET_3WithIndirectIndexIYCopyD (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBDB] = new FZ80::SET_3WithIndirectIndexIYCopyE (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBDC] = new FZ80::SET_3WithIndirectIndexIYCopyH (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBDD] = new FZ80::SET_3WithIndirectIndexIYCopyL (opcodeFetchWaitStates);	// Undocumented
	CBInstructions [0xCBE7]		= new FZ80::SET_4WithA (opcodeFetchWaitStates);
	CBInstructions [0xCBE0]		= new FZ80::SET_4WithB (opcodeFetchWaitStates);
	CBInstructions [0xCBE1]		= new FZ80::SET_4WithC (opcodeFetchWaitStates);
	CBInstructions [0xCBE2]		= new FZ80::SET_4WithD (opcodeFetchWaitStates);
	CBInstructions [0xCBE3]		= new FZ80::SET_4WithE (opcodeFetchWaitStates);
	CBInstructions [0xCBE4]		= new FZ80::SET_4WithH (opcodeFetchWaitStates);
	CBInstructions [0xCBE5]		= new FZ80::SET_4WithL (opcodeFetchWaitStates);
	CBInstructions [0xCBE6]		= new FZ80::SET_4WithIndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCBE6] = new FZ80::SET_4WithIndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCBE7] = new FZ80::SET_4WithIndirectIndexIXCopyA (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBE0] = new FZ80::SET_4WithIndirectIndexIXCopyB (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBE1] = new FZ80::SET_4WithIndirectIndexIXCopyC (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBE2] = new FZ80::SET_4WithIndirectIndexIXCopyD (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBE3] = new FZ80::SET_4WithIndirectIndexIXCopyE (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBE4] = new FZ80::SET_4WithIndirectIndexIXCopyH (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBE5] = new FZ80::SET_4WithIndirectIndexIXCopyL (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBE6] = new FZ80::SET_4WithIndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCBE7] = new FZ80::SET_4WithIndirectIndexIYCopyA (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBE0] = new FZ80::SET_4WithIndirectIndexIYCopyB (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBE1] = new FZ80::SET_4WithIndirectIndexIYCopyC (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBE2] = new FZ80::SET_4WithIndirectIndexIYCopyD (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBE3] = new FZ80::SET_4WithIndirectIndexIYCopyE (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBE4] = new FZ80::SET_4WithIndirectIndexIYCopyH (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBE5] = new FZ80::SET_4WithIndirectIndexIYCopyL (opcodeFetchWaitStates);	// Undocumented
	CBInstructions [0xCBEF]		= new FZ80::SET_5WithA (opcodeFetchWaitStates);
	CBInstructions [0xCBE8]		= new FZ80::SET_5WithB (opcodeFetchWaitStates);
	CBInstructions [0xCBE9]		= new FZ80::SET_5WithC (opcodeFetchWaitStates);
	CBInstructions [0xCBEA]		= new FZ80::SET_5WithD (opcodeFetchWaitStates);
	CBInstructions [0xCBEB]		= new FZ80::SET_5WithE (opcodeFetchWaitStates);
	CBInstructions [0xCBEC]		= new FZ80::SET_5WithH (opcodeFetchWaitStates);
	CBInstructions [0xCBED]		= new FZ80::SET_5WithL (opcodeFetchWaitStates);
	CBInstructions [0xCBEE]		= new FZ80::SET_5WithIndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCBEE] = new FZ80::SET_5WithIndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCBEF] = new FZ80::SET_5WithIndirectIndexIXCopyA (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBE8] = new FZ80::SET_5WithIndirectIndexIXCopyB (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBE9] = new FZ80::SET_5WithIndirectIndexIXCopyC (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBEA] = new FZ80::SET_5WithIndirectIndexIXCopyD (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBEB] = new FZ80::SET_5WithIndirectIndexIXCopyE (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBEC] = new FZ80::SET_5WithIndirectIndexIXCopyH (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBED] = new FZ80::SET_5WithIndirectIndexIXCopyL (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBEE] = new FZ80::SET_5WithIndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCBEF] = new FZ80::SET_5WithIndirectIndexIYCopyA (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBE8] = new FZ80::SET_5WithIndirectIndexIYCopyB (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBE9] = new FZ80::SET_5WithIndirectIndexIYCopyC (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBEA] = new FZ80::SET_5WithIndirectIndexIYCopyD (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBEB] = new FZ80::SET_5WithIndirectIndexIYCopyE (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBEC] = new FZ80::SET_5WithIndirectIndexIYCopyH (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBED] = new FZ80::SET_5WithIndirectIndexIYCopyL (opcodeFetchWaitStates);	// Undocumented
	CBInstructions [0xCBF7]		= new FZ80::SET_6WithA (opcodeFetchWaitStates);
	CBInstructions [0xCBF0]		= new FZ80::SET_6WithB (opcodeFetchWaitStates);
	CBInstructions [0xCBF1]		= new FZ80::SET_6WithC (opcodeFetchWaitStates);
	CBInstructions [0xCBF2]		= new FZ80::SET_6WithD (opcodeFetchWaitStates);
	CBInstructions [0xCBF3]		= new FZ80::SET_6WithE (opcodeFetchWaitStates);
	CBInstructions [0xCBF4]		= new FZ80::SET_6WithH (opcodeFetchWaitStates);
	CBInstructions [0xCBF5]		= new FZ80::SET_6WithL (opcodeFetchWaitStates);
	CBInstructions [0xCBF6]		= new FZ80::SET_6WithIndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCBF6] = new FZ80::SET_6WithIndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCBF7] = new FZ80::SET_6WithIndirectIndexIXCopyA (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBF0] = new FZ80::SET_6WithIndirectIndexIXCopyB (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBF1] = new FZ80::SET_6WithIndirectIndexIXCopyC (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBF2] = new FZ80::SET_6WithIndirectIndexIXCopyD (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBF3] = new FZ80::SET_6WithIndirectIndexIXCopyE (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBF4] = new FZ80::SET_6WithIndirectIndexIXCopyH (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBF5] = new FZ80::SET_6WithIndirectIndexIXCopyL (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBF6] = new FZ80::SET_6WithIndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCBF7] = new FZ80::SET_6WithIndirectIndexIYCopyA (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBF0] = new FZ80::SET_6WithIndirectIndexIYCopyB (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBF1] = new FZ80::SET_6WithIndirectIndexIYCopyC (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBF2] = new FZ80::SET_6WithIndirectIndexIYCopyD (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBF3] = new FZ80::SET_6WithIndirectIndexIYCopyE (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBF4] = new FZ80::SET_6WithIndirectIndexIYCopyH (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBF5] = new FZ80::SET_6WithIndirectIndexIYCopyL (opcodeFetchWaitStates);	// Undocumented
	CBInstructions [0xCBFF]		= new FZ80::SET_7WithA (opcodeFetchWaitStates);
	CBInstructions [0xCBF8]		= new FZ80::SET_7WithB (opcodeFetchWaitStates);
	CBInstructions [0xCBF9]		= new FZ80::SET_7WithC (opcodeFetchWaitStates);
	CBInstructions [0xCBFA]		= new FZ80::SET_7WithD (opcodeFetchWaitStates);
	CBInstructions [0xCBFB]		= new FZ80::SET_7WithE (opcodeFetchWaitStates);
	CBInstructions [0xCBFC]		= new FZ80::SET_7WithH (opcodeFetchWaitStates);
	CBInstructions [0xCBFD]		= new FZ80::SET_7WithL (opcodeFetchWaitStates);
	CBInstructions [0xCBFE]		= new FZ80::SET_7WithIndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCBFE] = new FZ80::SET_7WithIndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCBFF] = new FZ80::SET_7WithIndirectIndexIXCopyA (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBF8] = new FZ80::SET_7WithIndirectIndexIXCopyB (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBF9] = new FZ80::SET_7WithIndirectIndexIXCopyC (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBFA] = new FZ80::SET_7WithIndirectIndexIXCopyD (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBFB] = new FZ80::SET_7WithIndirectIndexIXCopyE (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBFC] = new FZ80::SET_7WithIndirectIndexIXCopyH (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBFD] = new FZ80::SET_7WithIndirectIndexIXCopyL (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBFE] = new FZ80::SET_7WithIndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCBFF] = new FZ80::SET_7WithIndirectIndexIYCopyA (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBF8] = new FZ80::SET_7WithIndirectIndexIYCopyB (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBF9] = new FZ80::SET_7WithIndirectIndexIYCopyC (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBFA] = new FZ80::SET_7WithIndirectIndexIYCopyD (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBFB] = new FZ80::SET_7WithIndirectIndexIYCopyE (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBFC] = new FZ80::SET_7WithIndirectIndexIYCopyH (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBFD] = new FZ80::SET_7WithIndirectIndexIYCopyL (opcodeFetchWaitStates);	// Undocumented

	// RES
	CBInstructions [0xCB87]		= new FZ80::RES_0WithA (opcodeFetchWaitStates);
	CBInstructions [0xCB80]		= new FZ80::RES_0WithB (opcodeFetchWaitStates);
	CBInstructions [0xCB81]		= new FZ80::RES_0WithC (opcodeFetchWaitStates);
	CBInstructions [0xCB82]		= new FZ80::RES_0WithD (opcodeFetchWaitStates);
	CBInstructions [0xCB83]		= new FZ80::RES_0WithE (opcodeFetchWaitStates);
	CBInstructions [0xCB84]		= new FZ80::RES_0WithH (opcodeFetchWaitStates);
	CBInstructions [0xCB85]		= new FZ80::RES_0WithL (opcodeFetchWaitStates);
	CBInstructions [0xCB86]		= new FZ80::RES_0WithIndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB86] = new FZ80::RES_0WithIndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB87] = new FZ80::RES_0WithIndirectIndexIXCopyA (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCB80] = new FZ80::RES_0WithIndirectIndexIXCopyB (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCB81] = new FZ80::RES_0WithIndirectIndexIXCopyC (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCB82] = new FZ80::RES_0WithIndirectIndexIXCopyD (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCB83] = new FZ80::RES_0WithIndirectIndexIXCopyE (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCB84] = new FZ80::RES_0WithIndirectIndexIXCopyH (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCB85] = new FZ80::RES_0WithIndirectIndexIXCopyL (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCB86] = new FZ80::RES_0WithIndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCB87] = new FZ80::RES_0WithIndirectIndexIYCopyA (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCB80] = new FZ80::RES_0WithIndirectIndexIYCopyB (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCB81] = new FZ80::RES_0WithIndirectIndexIYCopyC (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCB82] = new FZ80::RES_0WithIndirectIndexIYCopyD (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCB83] = new FZ80::RES_0WithIndirectIndexIYCopyE (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCB84] = new FZ80::RES_0WithIndirectIndexIYCopyH (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCB85] = new FZ80::RES_0WithIndirectIndexIYCopyL (opcodeFetchWaitStates);	// Undocumented
	CBInstructions [0xCB8F]		= new FZ80::RES_1WithA (opcodeFetchWaitStates);
	CBInstructions [0xCB88]		= new FZ80::RES_1WithB (opcodeFetchWaitStates);
	CBInstructions [0xCB89]		= new FZ80::RES_1WithC (opcodeFetchWaitStates);
	CBInstructions [0xCB8A]		= new FZ80::RES_1WithD (opcodeFetchWaitStates);
	CBInstructions [0xCB8B]		= new FZ80::RES_1WithE (opcodeFetchWaitStates);
	CBInstructions [0xCB8C]		= new FZ80::RES_1WithH (opcodeFetchWaitStates);
	CBInstructions [0xCB8D]		= new FZ80::RES_1WithL (opcodeFetchWaitStates);
	CBInstructions [0xCB8E]		= new FZ80::RES_1WithIndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB8E] = new FZ80::RES_1WithIndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB8F] = new FZ80::RES_1WithIndirectIndexIXCopyA (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCB88] = new FZ80::RES_1WithIndirectIndexIXCopyB (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCB89] = new FZ80::RES_1WithIndirectIndexIXCopyC (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCB8A] = new FZ80::RES_1WithIndirectIndexIXCopyD (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCB8B] = new FZ80::RES_1WithIndirectIndexIXCopyE (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCB8C] = new FZ80::RES_1WithIndirectIndexIXCopyH (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCB8D] = new FZ80::RES_1WithIndirectIndexIXCopyL (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCB8E] = new FZ80::RES_1WithIndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCB8F] = new FZ80::RES_1WithIndirectIndexIYCopyA (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCB88] = new FZ80::RES_1WithIndirectIndexIYCopyB (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCB89] = new FZ80::RES_1WithIndirectIndexIYCopyC (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCB8A] = new FZ80::RES_1WithIndirectIndexIYCopyD (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCB8B] = new FZ80::RES_1WithIndirectIndexIYCopyE (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCB8C] = new FZ80::RES_1WithIndirectIndexIYCopyH (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCB8D] = new FZ80::RES_1WithIndirectIndexIYCopyL (opcodeFetchWaitStates);	// Undocumented
	CBInstructions [0xCB97]		= new FZ80::RES_2WithA (opcodeFetchWaitStates);
	CBInstructions [0xCB90]		= new FZ80::RES_2WithB (opcodeFetchWaitStates);
	CBInstructions [0xCB91]		= new FZ80::RES_2WithC (opcodeFetchWaitStates);
	CBInstructions [0xCB92]		= new FZ80::RES_2WithD (opcodeFetchWaitStates);
	CBInstructions [0xCB93]		= new FZ80::RES_2WithE (opcodeFetchWaitStates);
	CBInstructions [0xCB94]		= new FZ80::RES_2WithH (opcodeFetchWaitStates);
	CBInstructions [0xCB95]		= new FZ80::RES_2WithL (opcodeFetchWaitStates);
	CBInstructions [0xCB96]		= new FZ80::RES_2WithIndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB96] = new FZ80::RES_2WithIndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB97] = new FZ80::RES_2WithIndirectIndexIXCopyA (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCB90] = new FZ80::RES_2WithIndirectIndexIXCopyB (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCB91] = new FZ80::RES_2WithIndirectIndexIXCopyC (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCB92] = new FZ80::RES_2WithIndirectIndexIXCopyD (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCB93] = new FZ80::RES_2WithIndirectIndexIXCopyE (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCB94] = new FZ80::RES_2WithIndirectIndexIXCopyH (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCB95] = new FZ80::RES_2WithIndirectIndexIXCopyL (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCB96] = new FZ80::RES_2WithIndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCB97] = new FZ80::RES_2WithIndirectIndexIYCopyA (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCB90] = new FZ80::RES_2WithIndirectIndexIYCopyB (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCB91] = new FZ80::RES_2WithIndirectIndexIYCopyC (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCB92] = new FZ80::RES_2WithIndirectIndexIYCopyD (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCB93] = new FZ80::RES_2WithIndirectIndexIYCopyE (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCB94] = new FZ80::RES_2WithIndirectIndexIYCopyH (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCB95] = new FZ80::RES_2WithIndirectIndexIYCopyL (opcodeFetchWaitStates);	// Undocumented
	CBInstructions [0xCB9F]		= new FZ80::RES_3WithA (opcodeFetchWaitStates);
	CBInstructions [0xCB98]		= new FZ80::RES_3WithB (opcodeFetchWaitStates);
	CBInstructions [0xCB99]		= new FZ80::RES_3WithC (opcodeFetchWaitStates);
	CBInstructions [0xCB9A]		= new FZ80::RES_3WithD (opcodeFetchWaitStates);
	CBInstructions [0xCB9B]		= new FZ80::RES_3WithE (opcodeFetchWaitStates);
	CBInstructions [0xCB9C]		= new FZ80::RES_3WithH (opcodeFetchWaitStates);
	CBInstructions [0xCB9D]		= new FZ80::RES_3WithL (opcodeFetchWaitStates);
	CBInstructions [0xCB9E]		= new FZ80::RES_3WithIndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB9E] = new FZ80::RES_3WithIndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCB9F] = new FZ80::RES_3WithIndirectIndexIXCopyA (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCB98] = new FZ80::RES_3WithIndirectIndexIXCopyB (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCB99] = new FZ80::RES_3WithIndirectIndexIXCopyC (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCB9A] = new FZ80::RES_3WithIndirectIndexIXCopyD (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCB9B] = new FZ80::RES_3WithIndirectIndexIXCopyE (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCB9C] = new FZ80::RES_3WithIndirectIndexIXCopyH (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCB9D] = new FZ80::RES_3WithIndirectIndexIXCopyL (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCB9E] = new FZ80::RES_3WithIndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCB9F] = new FZ80::RES_3WithIndirectIndexIYCopyA (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCB98] = new FZ80::RES_3WithIndirectIndexIYCopyB (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCB99] = new FZ80::RES_3WithIndirectIndexIYCopyC (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCB9A] = new FZ80::RES_3WithIndirectIndexIYCopyD (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCB9B] = new FZ80::RES_3WithIndirectIndexIYCopyE (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCB9C] = new FZ80::RES_3WithIndirectIndexIYCopyH (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCB9D] = new FZ80::RES_3WithIndirectIndexIYCopyL (opcodeFetchWaitStates);	// Undocumented
	CBInstructions [0xCBA7]		= new FZ80::RES_4WithA (opcodeFetchWaitStates);
	CBInstructions [0xCBA0]		= new FZ80::RES_4WithB (opcodeFetchWaitStates);
	CBInstructions [0xCBA1]		= new FZ80::RES_4WithC (opcodeFetchWaitStates);
	CBInstructions [0xCBA2]		= new FZ80::RES_4WithD (opcodeFetchWaitStates);
	CBInstructions [0xCBA3]		= new FZ80::RES_4WithE (opcodeFetchWaitStates);
	CBInstructions [0xCBA4]		= new FZ80::RES_4WithH (opcodeFetchWaitStates);
	CBInstructions [0xCBA5]		= new FZ80::RES_4WithL (opcodeFetchWaitStates);
	CBInstructions [0xCBA6]		= new FZ80::RES_4WithIndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCBA6] = new FZ80::RES_4WithIndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCBA7] = new FZ80::RES_4WithIndirectIndexIXCopyA (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBA0] = new FZ80::RES_4WithIndirectIndexIXCopyB (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBA1] = new FZ80::RES_4WithIndirectIndexIXCopyC (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBA2] = new FZ80::RES_4WithIndirectIndexIXCopyD (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBA3] = new FZ80::RES_4WithIndirectIndexIXCopyE (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBA4] = new FZ80::RES_4WithIndirectIndexIXCopyH (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBA5] = new FZ80::RES_4WithIndirectIndexIXCopyL (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBA6] = new FZ80::RES_4WithIndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCBA7] = new FZ80::RES_4WithIndirectIndexIYCopyA (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBA0] = new FZ80::RES_4WithIndirectIndexIYCopyB (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBA1] = new FZ80::RES_4WithIndirectIndexIYCopyC (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBA2] = new FZ80::RES_4WithIndirectIndexIYCopyD (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBA3] = new FZ80::RES_4WithIndirectIndexIYCopyE (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBA4] = new FZ80::RES_4WithIndirectIndexIYCopyH (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBA5] = new FZ80::RES_4WithIndirectIndexIYCopyL (opcodeFetchWaitStates);	// Undocumented
	CBInstructions [0xCBAF]		= new FZ80::RES_5WithA (opcodeFetchWaitStates);
	CBInstructions [0xCBA8]		= new FZ80::RES_5WithB (opcodeFetchWaitStates);
	CBInstructions [0xCBA9]		= new FZ80::RES_5WithC (opcodeFetchWaitStates);
	CBInstructions [0xCBAA]		= new FZ80::RES_5WithD (opcodeFetchWaitStates);
	CBInstructions [0xCBAB]		= new FZ80::RES_5WithE (opcodeFetchWaitStates);
	CBInstructions [0xCBAC]		= new FZ80::RES_5WithH (opcodeFetchWaitStates);
	CBInstructions [0xCBAD]		= new FZ80::RES_5WithL (opcodeFetchWaitStates);
	CBInstructions [0xCBAE]		= new FZ80::RES_5WithIndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCBAE] = new FZ80::RES_5WithIndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCBAF] = new FZ80::RES_5WithIndirectIndexIXCopyA (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBA8] = new FZ80::RES_5WithIndirectIndexIXCopyB (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBA9] = new FZ80::RES_5WithIndirectIndexIXCopyC (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBAA] = new FZ80::RES_5WithIndirectIndexIXCopyD (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBAB] = new FZ80::RES_5WithIndirectIndexIXCopyE (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBAC] = new FZ80::RES_5WithIndirectIndexIXCopyH (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBAD] = new FZ80::RES_5WithIndirectIndexIXCopyL (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBAE] = new FZ80::RES_5WithIndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCBAF] = new FZ80::RES_5WithIndirectIndexIYCopyA (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBA8] = new FZ80::RES_5WithIndirectIndexIYCopyB (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBA9] = new FZ80::RES_5WithIndirectIndexIYCopyC (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBAA] = new FZ80::RES_5WithIndirectIndexIYCopyD (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBAB] = new FZ80::RES_5WithIndirectIndexIYCopyE (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBAC] = new FZ80::RES_5WithIndirectIndexIYCopyH (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBAD] = new FZ80::RES_5WithIndirectIndexIYCopyL (opcodeFetchWaitStates);	// Undocumented
	CBInstructions [0xCBB7]		= new FZ80::RES_6WithA (opcodeFetchWaitStates);
	CBInstructions [0xCBB0]		= new FZ80::RES_6WithB (opcodeFetchWaitStates);
	CBInstructions [0xCBB1]		= new FZ80::RES_6WithC (opcodeFetchWaitStates);
	CBInstructions [0xCBB2]		= new FZ80::RES_6WithD (opcodeFetchWaitStates);
	CBInstructions [0xCBB3]		= new FZ80::RES_6WithE (opcodeFetchWaitStates);
	CBInstructions [0xCBB4]		= new FZ80::RES_6WithH (opcodeFetchWaitStates);
	CBInstructions [0xCBB5]		= new FZ80::RES_6WithL (opcodeFetchWaitStates);
	CBInstructions [0xCBB6]		= new FZ80::RES_6WithIndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCBB6] = new FZ80::RES_6WithIndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCBB7] = new FZ80::RES_6WithIndirectIndexIXCopyA (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBB0] = new FZ80::RES_6WithIndirectIndexIXCopyB (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBB1] = new FZ80::RES_6WithIndirectIndexIXCopyC (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBB2] = new FZ80::RES_6WithIndirectIndexIXCopyD (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBB3] = new FZ80::RES_6WithIndirectIndexIXCopyE (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBB4] = new FZ80::RES_6WithIndirectIndexIXCopyH (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBB5] = new FZ80::RES_6WithIndirectIndexIXCopyL (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBB6] = new FZ80::RES_6WithIndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCBB7] = new FZ80::RES_6WithIndirectIndexIYCopyA (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBB0] = new FZ80::RES_6WithIndirectIndexIYCopyB (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBB1] = new FZ80::RES_6WithIndirectIndexIYCopyC (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBB2] = new FZ80::RES_6WithIndirectIndexIYCopyD (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBB3] = new FZ80::RES_6WithIndirectIndexIYCopyE (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBB4] = new FZ80::RES_6WithIndirectIndexIYCopyH (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBB5] = new FZ80::RES_6WithIndirectIndexIYCopyL (opcodeFetchWaitStates);	// Undocumented
	CBInstructions [0xCBBF]		= new FZ80::RES_7WithA (opcodeFetchWaitStates);
	CBInstructions [0xCBB8]		= new FZ80::RES_7WithB (opcodeFetchWaitStates);
	CBInstructions [0xCBB9]		= new FZ80::RES_7WithC (opcodeFetchWaitStates);
	CBInstructions [0xCBBA]		= new FZ80::RES_7WithD (opcodeFetchWaitStates);
	CBInstructions [0xCBBB]		= new FZ80::RES_7WithE (opcodeFetchWaitStates);
	CBInstructions [0xCBBC]		= new FZ80::RES_7WithH (opcodeFetchWaitStates);
	CBInstructions [0xCBBD]		= new FZ80::RES_7WithL (opcodeFetchWaitStates);
	CBInstructions [0xCBBE]		= new FZ80::RES_7WithIndirectHL (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCBBE] = new FZ80::RES_7WithIndirectIndexIX (opcodeFetchWaitStates);
	DDCBInstructions [0xDDCBBF] = new FZ80::RES_7WithIndirectIndexIXCopyA (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBB8] = new FZ80::RES_7WithIndirectIndexIXCopyB (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBB9] = new FZ80::RES_7WithIndirectIndexIXCopyC (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBBA] = new FZ80::RES_7WithIndirectIndexIXCopyD (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBBB] = new FZ80::RES_7WithIndirectIndexIXCopyE (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBBC] = new FZ80::RES_7WithIndirectIndexIXCopyH (opcodeFetchWaitStates);	// Undocumented
	DDCBInstructions [0xDDCBBD] = new FZ80::RES_7WithIndirectIndexIXCopyL (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBBE] = new FZ80::RES_7WithIndirectIndexIY (opcodeFetchWaitStates);
	FDCBInstructions [0xFDCBBF] = new FZ80::RES_7WithIndirectIndexIYCopyA (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBB8] = new FZ80::RES_7WithIndirectIndexIYCopyB (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBB9] = new FZ80::RES_7WithIndirectIndexIYCopyC (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBBA] = new FZ80::RES_7WithIndirectIndexIYCopyD (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBBB] = new FZ80::RES_7WithIndirectIndexIYCopyE (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBBC] = new FZ80::RES_7WithIndirectIndexIYCopyH (opcodeFetchWaitStates);	// Undocumented
	FDCBInstructions [0xFDCBBD] = new FZ80::RES_7WithIndirectIndexIYCopyL (opcodeFetchWaitStates);	// Undocumented

	// JP
	result [0xC3]				= new FZ80::JP (opcodeFetchWaitStates);
	result [0xC2]				= new FZ80::JP_NZ (opcodeFetchWaitStates);
	result [0xCA]				= new FZ80::JP_Z (opcodeFetchWaitStates);
	result [0xD2]				= new FZ80::JP_NC (opcodeFetchWaitStates);
	result [0xDA]				= new FZ80::JP_C (opcodeFetchWaitStates);
	result [0xE2]				= new FZ80::JP_PO (opcodeFetchWaitStates);
	result [0xEA]				= new FZ80::JP_PE (opcodeFetchWaitStates);
	result [0xF2]				= new FZ80::JP_P (opcodeFetchWaitStates);
	result [0xFA]				= new FZ80::JP_M (opcodeFetchWaitStates);
	result [0xE9]				= new FZ80::JP_IndirectHL (opcodeFetchWaitStates);
	DDInstructions [0xDDE9]		= new FZ80::JP_IndirectIX (opcodeFetchWaitStates);
	FDInstructions [0xFDE9]		= new FZ80::JP_IndirectIY (opcodeFetchWaitStates);

	// JR
	result [0x18]				= new FZ80::JR (opcodeFetchWaitStates);
	result [0x20]				= new FZ80::JR_NZ (opcodeFetchWaitStates);
	result [0x28]				= new FZ80::JR_Z (opcodeFetchWaitStates);
	result [0x30]				= new FZ80::JR_NC (opcodeFetchWaitStates);
	result [0x38]				= new FZ80::JR_C (opcodeFetchWaitStates);

	// DJNZ
	result [0x10]				= new FZ80::DJNZ (opcodeFetchWaitStates);

	// CALL
	result [0xCD]				= new FZ80::CALL (opcodeFetchWaitStates);
	result [0xC4]				= new FZ80::CALL_NZ (opcodeFetchWaitStates);
	result [0xCC]				= new FZ80::CALL_Z (opcodeFetchWaitStates);
	result [0xD4]				= new FZ80::CALL_NC (opcodeFetchWaitStates);
	result [0xDC]				= new FZ80::CALL_C (opcodeFetchWaitStates);
	result [0xE4]				= new FZ80::CALL_PO (opcodeFetchWaitStates);
	result [0xEC]				= new FZ80::CALL_PE (opcodeFetchWaitStates);
	result [0xF4]				= new FZ80::CALL_P (opcodeFetchWaitStates);
	result [0xFC]				= new FZ80::CALL_M (opcodeFetchWaitStates);

	// RST
	result [0xC7]				= new FZ80::RST_00 (opcodeFetchWaitStates);
	result [0xCF]				= new FZ80::RST_08 (opcodeFetchWaitStates);
	result [0xD7]				= new FZ80::RST_10 (opcodeFetchWaitStates);
	result [0xDF]				= new FZ80::RST_18 (opcodeFetchWaitStates);
	result [0xE7]				= new FZ80::RST_20 (opcodeFetchWaitStates);
	result [0xEF]				= new FZ80::RST_28 (opcodeFetchWaitStates);
	result [0xF7]				= new FZ80::RST_30 (opcodeFetchWaitStates);
	result [0xFF]				= new FZ80::RST_38 (opcodeFetchWaitStates);

	// RET
	result [0xC9]				= new FZ80::RET (opcodeFetchWaitStates);
	result [0xC0]				= new FZ80::RET_NZ (opcodeFetchWaitStates);
	result [0xC8]				= new FZ80::RET_Z (opcodeFetchWaitStates);
	result [0xD0]				= new FZ80::RET_NC (opcodeFetchWaitStates);
	result [0xD8]				= new FZ80::RET_C (opcodeFetchWaitStates);
	result [0xE0]				= new FZ80::RET_PO (opcodeFetchWaitStates);
	result [0xE8]				= new FZ80::RET_PE (opcodeFetchWaitStates);
	result [0xF0]				= new FZ80::RET_P (opcodeFetchWaitStates);
	result [0xF8]				= new FZ80::RET_M (opcodeFetchWaitStates);
	EDInstructions [0xED4D]		= new FZ80::RET_I (opcodeFetchWaitStates);
	EDInstructions [0xED45]		= new FZ80::RET_N (opcodeFetchWaitStates);

	// IN: Read the value from a port!
	result [0xDB]				= new FZ80::IN_A (opcodeFetchWaitStates);
	EDInstructions [0xED78]		= new FZ80::IN_AFromC (opcodeFetchWaitStates);
	EDInstructions [0xED40]		= new FZ80::IN_BFromC (opcodeFetchWaitStates);
	EDInstructions [0xED48]		= new FZ80::IN_CFromC (opcodeFetchWaitStates);
	EDInstructions [0xED50]		= new FZ80::IN_DFromC (opcodeFetchWaitStates);
	EDInstructions [0xED58]		= new FZ80::IN_EFromC (opcodeFetchWaitStates);
	EDInstructions [0xED60]		= new FZ80::IN_HFromC (opcodeFetchWaitStates);
	EDInstructions [0xED68]		= new FZ80::IN_LFromC (opcodeFetchWaitStates);
	EDInstructions [0xED70]		= new FZ80::IN_FFromC (opcodeFetchWaitStates);					// Undocumented

	// IN Block
	EDInstructions [0xEDA2]		= new FZ80::INI (opcodeFetchWaitStates);
	EDInstructions [0xEDB2]		= new FZ80::INIR (opcodeFetchWaitStates);
	EDInstructions [0xEDAA]		= new FZ80::IND (opcodeFetchWaitStates);
	EDInstructions [0xEDBA]		= new FZ80::INDR (opcodeFetchWaitStates);

	// OUT: Move the value to a port!
	result [0xD3]				= new FZ80::OUT_A (opcodeFetchWaitStates);
	EDInstructions [0xED79]		= new FZ80::OUT_AToC (opcodeFetchWaitStates);
	EDInstructions [0xED41]		= new FZ80::OUT_BToC (opcodeFetchWaitStates);
	EDInstructions [0xED49]		= new FZ80::OUT_CToC (opcodeFetchWaitStates);
	EDInstructions [0xED51]		= new FZ80::OUT_DToC (opcodeFetchWaitStates);
	EDInstructions [0xED59]		= new FZ80::OUT_EToC (opcodeFetchWaitStates);
	EDInstructions [0xED61]		= new FZ80::OUT_HToC (opcodeFetchWaitStates);
	EDInstructions [0xED69]		= new FZ80::OUT_LToC (opcodeFetchWaitStates);
	EDInstructions [0xED71]		= new FZ80::OUT_0ToC (opcodeFetchWaitStates);					// Undocumented

	// OUT Block
	EDInstructions [0xEDA3]		= new FZ80::OUTI (opcodeFetchWaitStates);
	EDInstructions [0xEDB3]		= new FZ80::OTIR (opcodeFetchWaitStates);
	EDInstructions [0xEDAB]		= new FZ80::OUTD (opcodeFetchWaitStates);
	EDInstructions [0xEDBB]		= new FZ80::OTDR (opcodeFetchWaitStates);

	// There are two levels of abstraction!
	// Add the bit instruction groups into their parent groups...
	DDInstructions [0xDDCB]		= new FZ80::Byte4InstructionCode (0xDDCB, DDCBInstructions);
	FDInstructions [0xFDCB]		= new FZ80::Byte4InstructionCode (0xFDCB, FDCBInstructions);
	// ...and then add the groups intoain set of instructions...
	result [0xCB]				= new FZ80::Byte2InstructionCode (0xCB, CBInstructions, opcodeFetchWaitStates);
	result [0xDD]				= new FZ80::Byte2InstructionCode (0xDD, DDInstructions, opcodeFetchWaitStates);
	result [0xED]				= new FZ80::Byte2InstructionCode (0xED, EDInstructions, opcodeFetchWaitStates);
	result [0xFD]				= new FZ80::Byte2InstructionCode (0xFD, FDInstructions, opcodeFetchWaitStates);

	return (result);
}
