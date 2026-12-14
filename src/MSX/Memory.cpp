#include <MSX/Memory.hpp>

MSX::SubSlotRegisters* MSX::SubSlotRegisters::_instance = nullptr;

// ---
MSX::LastPagePhysicalStorageSubset::LastPagePhysicalStorageSubset 
		(int id,
		 MCHEmul::PhysicalStorage* ps, size_t pp, const MCHEmul::Address& iA, size_t s)
	: MCHEmul::PhysicalStorageSubset (id, ps, pp, iA, s),
	  _slotNumber (0), // Assigned later...
	  _lastValueRead (MCHEmul::UByte::_0)
{
	// The only useful variable is _slotNumber, the other ones are not used...
	unsigned char sslot, page;
	MSX::Memory::getSlotSubSlotAndPageForMemoryElement (id, _slotNumber, sslot, page);

	// The actions in this set are not buffered...
	// ...just to allow the changes in the configuration immediately...
	setBufferMemorySetCommands (false);
}

// ---
void MSX::LastPagePhysicalStorageSubset::initialize ()
{
	// Restore the storage without accessing the secondary slot register.
	for (size_t i = 0; i < size (); i++)
		MCHEmul::PhysicalStorageSubset::setValue (i, _defaultData [i]);
}

// ---
void MSX::LastPagePhysicalStorageSubset::setValue (size_t nB, const MCHEmul::UByte& v)
{
	if (isSubSlotRegister (nB))
		MSX::SubSlotRegisters::instance () -> setSubSlotRegister (_slotNumber, v);
	else
		MCHEmul::PhysicalStorageSubset::setValue (nB, v);
}

// ---
const MCHEmul::UByte& MSX::LastPagePhysicalStorageSubset::readValue (size_t nB) const
{
	if (isSubSlotRegister (nB))
		return (_lastValueRead =
			MSX::SubSlotRegisters::instance () -> subSlotRegister (_slotNumber));

	return (MCHEmul::PhysicalStorageSubset::readValue (nB));
}

// ---
MSX::EmptyPhysicalStorageLastPageSubset::EmptyPhysicalStorageLastPageSubset 
		(int id, const MCHEmul::UByte& fV,
		 MCHEmul::PhysicalStorage* ps, size_t pp, const MCHEmul::Address& iA, size_t s)
	: LastPagePhysicalStorageSubset (id, ps, pp, iA, s),
	  _fixValue (fV)
{
	// Nothing else...
}

// ---
void MSX::EmptyPhysicalStorageLastPageSubset::setValue (size_t nB, const MCHEmul::UByte& v)
{
	if (isSubSlotRegister (nB))
		MSX::SubSlotRegisters::instance () -> setSubSlotRegister (_slotNumber, v);
}

// ---
const MCHEmul::UByte& MSX::EmptyPhysicalStorageLastPageSubset::readValue (size_t nB) const
{
	if (isSubSlotRegister (nB))
		return (MSX::LastPagePhysicalStorageSubset::readValue (nB));

	return (_fixValue);
}

// ---
MSX::Memory::Memory (MSX::MSXModel* m, unsigned int cfg, 
		const std::string& lang)
	: MCHEmul::MemoryStack (0, m -> memoryContent (cfg), { },
		MCHEmul::Stack::Behaviour (true, false /** Pointing to the last written. */,
			false /** No overflow detection. */, -1)),
	  _model (m),
	  _configuration (cfg),
	  _ROM0 (nullptr), _ROM1 (nullptr), _BASICRAM (nullptr), _EMPTYBASICRAM (nullptr),
	  _memoryElements (),
	  _slotSubSlotActive { { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } } // The default values...
{
	// Just to create it...
	// ...defining the slots expanded or not expanded...
	MSX::SubSlotRegisters::instance (m -> expandedSlots ()); 

	// In the content...
	if (error () != MCHEmul::_NOERROR)
		return;

	if (physicalStorage (_ROM_SET) == nullptr) 
		{ _error = MCHEmul::_INIT_ERROR; return; }
	if (!_model -> loadROMOverForLanguage (physicalStorage (_ROM_SET), lang)) 
		{ _error = MCHEmul::_INIT_ERROR; return; }
	// All mappings of the BIOS restore the same ROM bytes on initialization.
	for (const auto& entry : view (_CPU_VIEW) -> subsets ())
		if (entry.second -> physicalStorage () == physicalStorage (_ROM_SET))
			entry.second -> fixDefaultValues ();

	// The basic elements...
	_ROM0 = subset (_ROMBIOS_SUBSET_0);
	_ROM1 = subset (_ROMBIOS_SUBSET_1);
	_BASICRAM = subset (_RAM16KSLOT0SUBSLOT0_SUBSET);
	_EMPTYBASICRAM = subset (_ERAM16KSLOT0SUBSLOT0_SUBSET);
	// None of them can be nullptr...
	if (_ROM0 == nullptr || _ROM1 == nullptr) // The other two can be nullptr, but not the ROM...
		{ _error = MCHEmul::_INIT_ERROR; return; }	
	// Create the internal variable _memoryElements, but it must follows the structure defined!
	if (!createMemoryElementsEntity ())
		{ _error = MCHEmul::_INIT_ERROR; return; }	

	// Finally, sets the configuration of the memory...
	setConfiguration (_configuration);
}

// ---
MSX::Memory::~Memory ()
{
	MSX::SubSlotRegisters::destroyInstance ();
}

// ---
void MSX::Memory::activeMemoryElementInSlotSubSlotAndPage
	(unsigned char slot, unsigned char sslot, unsigned char page)
{
	for (size_t i = 0; i < 4; i++)
	for (size_t j = 0; j < 4; j++)
	{
		const auto& elements = _memoryElements [i][j][page];
		const bool selected = (i == slot && j == sslot);
		for (const auto& k : elements)
		{
			// An empty page is visible only when selected and not covered by another element.
			const bool a = selected && (elements.size () == 1 ||
				(dynamic_cast <MCHEmul::EmptyPhysicalStorageSubset*> (k) == nullptr &&
				 dynamic_cast <MSX::EmptyPhysicalStorageLastPageSubset*> (k) == nullptr));

			k -> setActive (a);
			k -> setActiveForReading (a);
		}
	}
}

// ---
void MSX::Memory::activateSlotsPerPage (unsigned char spage0, unsigned char spage1, unsigned char spage2, unsigned spage3)
{
	// Changing the visible memory leaves the Z80 stack pointer in place.
	// Each page uses the corresponding two bits of its primary slot's subslot register.
	activeMemoryElementInSlotSubSlotAndPage
		(_slotSubSlotActive [0]._slot = spage0,
		 _slotSubSlotActive [0]._subSlot =
			(MSX::SubSlotRegisters::instance () -> justSubSlotRegister (spage0).value () & 0x03), 0);

	activeMemoryElementInSlotSubSlotAndPage
		(_slotSubSlotActive [1]._slot = spage1,
		 _slotSubSlotActive [1]._subSlot =
			(MSX::SubSlotRegisters::instance () -> justSubSlotRegister (spage1).value () & 0x0c) >> 2, 1);

	activeMemoryElementInSlotSubSlotAndPage
		(_slotSubSlotActive [2]._slot = spage2,
		 _slotSubSlotActive [2]._subSlot =
			(MSX::SubSlotRegisters::instance () -> justSubSlotRegister (spage2).value () & 0x30) >> 4, 2);

	activeMemoryElementInSlotSubSlotAndPage
		(_slotSubSlotActive [3]._slot = spage3,
		 _slotSubSlotActive [3]._subSlot =
			(MSX::SubSlotRegisters::instance () -> justSubSlotRegister (spage3).value () & 0xc0) >> 6, 3);
}

// ---
bool MSX::Memory::initialize ()
{
	bool result = MCHEmul::MemoryStack::initialize ();
	if (!result)
		return (false);

	// The Z80 can pull data already in memory before the first push.
	setNotUsed (false);

	// slot, subslot active per page = 0...
	for (size_t i = 0; i < 4; i++)
		_slotSubSlotActive [i] = { 0, 0 };

	// The active view has to be initially the CPU view...
	setCPUView ();

	return (true);
}

// ---
bool MSX::Memory::createMemoryElementsEntity ()
{
	// Organize the elements created in the memory per slot, subslot and page...
	// See the note in the header file of the Memory class...
	// IMPORTANT: To organize them, the id of the subset is used...
	// @see Memory class header...
	for (const auto& i : view (_CPU_VIEW) -> subsets ())
	{
		unsigned char slot, sslot, page;
		getSlotSubSlotAndPageForMemoryElement (i.first, slot, sslot, page);
		// Every page is 16k wide, 
		// but one memory element can be in many pages simultaneosly (depending on its size)...
		// For instance the BIOS ROM is 32k wide, so it will be in 2 pages...
		for (size_t j = 0; j < (i.second -> size () / 0x4000); j++)
			_memoryElements [(size_t) slot][(size_t) sslot][(size_t) page + j].emplace_back (i.second);
	}

	// There must be only a maximum of two elements per slot, subslot and page...
	// ...and when there are two elements, exactly one of them must represent empty memory.
	// The other has to be either RAM or ROM reflecting on top another element like a disk or a cartridge....
	// When adding a new element to the memory this method has to be executed again!
	bool result = true;
	for (size_t i = 0; i < 4 && result; i++) // Slot
	for (size_t j = 0; j < 4 && result; j++) // Subslot
	for (size_t k = 0; k < 4 && result; k++) // Page
	{
		unsigned cnt = 0;
		for (const auto& l : _memoryElements [i][j][k])
			if (dynamic_cast <MCHEmul::EmptyPhysicalStorageSubset*> (l) != nullptr ||
				dynamic_cast <MSX::EmptyPhysicalStorageLastPageSubset*> (l) != nullptr) cnt++;
		result = (_memoryElements [i][j][k].size () == 1) ||
				 (_memoryElements [i][j][k].size () == 2 && cnt == 1);
	}

	return (result);
}
