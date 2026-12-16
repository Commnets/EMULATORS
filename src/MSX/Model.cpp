#include <MSX/Model.hpp>
#include <MSX/Memory.hpp>
#include <MSX/Screen.hpp>
#include <MSX/Sound.hpp>
#include <MSX/DatasettePort.hpp>
#include <MSX/OSIO.hpp>
#include <MSX/VDP.hpp>
#include <MSX/PPI8255.hpp>
#include <MSX/AY38910.hpp>
#include <FZ80/INTInterrupt.hpp>

// ---
MSX::MSXModel::~MSXModel ()
{
	delete (_vdp);

	// But deleting VDP the graphical chip is not deleted...
}

// ---
MSX::Memory* MSX::MSXModel::memory (unsigned int cfg, const std::string& lang)
{
	// It is created here intead in the .hpp file to avoid recursive include...
	return ((_memory == nullptr)
		? (_memory = new MSX::Memory (this /** The model. */, cfg, lang)) : _memory);
}

// ---
MCHEmul::Chips MSX::MSXModel::createChips () const
{
	MCHEmul::Chips result;

    // Add the Graphical Chip....
    _vdp = const_cast <MSX::VDP*> (vdp ());
    result.insert (MCHEmul::Chips::value_type (_vdp -> id (),
		(MCHEmul::Chip*) _vdp -> graphicalChip ()));

	// Add the Sound Chip...
	_psg = const_cast <MSX::PSG*> (psg ());
	result.insert (MCHEmul::Chips::value_type (_psg -> id (),
		(MCHEmul::Chip*) _psg -> soundChip ()));

	// The PPI Chip, that is critical in communications...
	MSX::PPI8255* ppi = new MSX::PPI8255 (nullptr);
	result.insert (MCHEmul::Chips::value_type (ppi -> id (), ppi));

	return (result);
}

// ---
MCHEmul::IODevices MSX::MSXModel::createIODevices (const std::string& lang, void* nativeWindow) const
{
	MCHEmul::IODevices result;

	// The very basic systems...
	// The Screen...
	result.insert (MCHEmul::IODevices::value_type (MSX::Screen::_ID,
		(MCHEmul::IODevice*) new MSX::Screen
			(screenFrequency (),
			 vdp () -> numberColumns (),
			 vdp () -> numberRows (),
			 const_cast <MSX::VDP*> (vdp ()), // To avoid the const returned...
			 {
				{"Name", "Screen" },
				{ "Type", "Output" },
				{ "Frequency", std::to_string (screenFrequency ())
			 } }, nativeWindow))); // The data depends on the the screen frequency...

	// ...The sound system
	result.insert (MCHEmul::IODevices::value_type (MSX::SoundSystem::_ID,
		(MCHEmul::IODevice*) new MSX::SoundSystem ()));

	// ...and the IO system...
	// with the standard key
	result.insert (MCHEmul::IODevices::value_type
		(MSX::InputOSSystem::_ID, new MSX::InputOSSystem (keystrockedMap (lang))));

	// ..and also the Datasette port...
	result.insert (MCHEmul::IODevices::value_type (MSX::DatasetteIOPort::_ID,
		(MCHEmul::IODevice*) new MSX::DatasetteIOPort ()));

	return (result);
}

// ---
MSX::InputOSSystem::KeystrockesMap MSX::MSXModel::createKeystrockesMap (const std::string& lang) const
{
	// Standard MSX keyboard without numeric keypad.
	// Specific models can extend or modify this mapping.

	return (MSX::InputOSSystem::KeystrockesMap (
		{
			// Row 0
			{ SDL_SCANCODE_7,				{ std::make_pair (0, 7) } },
			{ SDL_SCANCODE_6,				{ std::make_pair (0, 6) } },
			{ SDL_SCANCODE_5,				{ std::make_pair (0, 5) } },
			{ SDL_SCANCODE_4,				{ std::make_pair (0, 4) } },
			{ SDL_SCANCODE_3,				{ std::make_pair (0, 3) } },
			{ SDL_SCANCODE_2,				{ std::make_pair (0, 2) } },
			{ SDL_SCANCODE_1,				{ std::make_pair (0, 1) } },
			{ SDL_SCANCODE_0,				{ std::make_pair (0, 0) } },
			// Row 1
			{ SDL_SCANCODE_SEMICOLON,		{ std::make_pair (1, 7) } },
			{ SDL_SCANCODE_RIGHTBRACKET,	{ std::make_pair (1, 6) } },
			{ SDL_SCANCODE_LEFTBRACKET,		{ std::make_pair (1, 5) } },
			{ SDL_SCANCODE_BACKSLASH,		{ std::make_pair (1, 4) } },
			{ SDL_SCANCODE_EQUALS,			{ std::make_pair (1, 3) } },
			{ SDL_SCANCODE_MINUS,			{ std::make_pair (1, 2) } },
			{ SDL_SCANCODE_9,				{ std::make_pair (1, 1) } },
			{ SDL_SCANCODE_8,				{ std::make_pair (1, 0) } },
			// Row 2
			{ SDL_SCANCODE_B,				{ std::make_pair (2, 7) } },
			{ SDL_SCANCODE_A,				{ std::make_pair (2, 6) } },
			{ SDL_SCANCODE_PAGEDOWN,		{ std::make_pair (2, 5) } }, // = DEAD
			{ SDL_SCANCODE_SLASH,			{ std::make_pair (2, 4) } },
			{ SDL_SCANCODE_PERIOD,			{ std::make_pair (2, 3) } },
			{ SDL_SCANCODE_COMMA,			{ std::make_pair (2, 2) } },
			{ SDL_SCANCODE_GRAVE,			{ std::make_pair (2, 1) } },
			{ SDL_SCANCODE_APOSTROPHE,		{ std::make_pair (2, 0) } },
			// Row 3
			{ SDL_SCANCODE_J,				{ std::make_pair (3, 7) } },
			{ SDL_SCANCODE_I,				{ std::make_pair (3, 6) } },
			{ SDL_SCANCODE_H,				{ std::make_pair (3, 5) } },
			{ SDL_SCANCODE_G,				{ std::make_pair (3, 4) } },
			{ SDL_SCANCODE_F,				{ std::make_pair (3, 3) } },
			{ SDL_SCANCODE_E,				{ std::make_pair (3, 2) } },
			{ SDL_SCANCODE_D,				{ std::make_pair (3, 1) } },
			{ SDL_SCANCODE_C,				{ std::make_pair (3, 0) } },
			// Row 4
			{ SDL_SCANCODE_R,				{ std::make_pair (4, 7) } },
			{ SDL_SCANCODE_Q,				{ std::make_pair (4, 6) } },
			{ SDL_SCANCODE_P,				{ std::make_pair (4, 5) } },
			{ SDL_SCANCODE_O,				{ std::make_pair (4, 4) } },
			{ SDL_SCANCODE_N,				{ std::make_pair (4, 3) } },
			{ SDL_SCANCODE_M,				{ std::make_pair (4, 2) } },
			{ SDL_SCANCODE_L,				{ std::make_pair (4, 1) } },
			{ SDL_SCANCODE_K,				{ std::make_pair (4, 0) } },
			// Row 5
			{ SDL_SCANCODE_Z,				{ std::make_pair (5, 7) } },
			{ SDL_SCANCODE_Y,				{ std::make_pair (5, 6) } },
			{ SDL_SCANCODE_X,				{ std::make_pair (5, 5) } },
			{ SDL_SCANCODE_W,				{ std::make_pair (5, 4) } },
			{ SDL_SCANCODE_V,				{ std::make_pair (5, 3) } },
			{ SDL_SCANCODE_U,				{ std::make_pair (5, 2) } },
			{ SDL_SCANCODE_T,				{ std::make_pair (5, 1) } },
			{ SDL_SCANCODE_S,				{ std::make_pair (5, 0) } },
			// Row 6
			{ SDL_SCANCODE_F3,				{ std::make_pair (6, 7) } },
			{ SDL_SCANCODE_F2,				{ std::make_pair (6, 6) } },
			{ SDL_SCANCODE_F1,				{ std::make_pair (6, 5) } },
			{ SDL_SCANCODE_LALT,			{ std::make_pair (6, 4) } }, // = CODE
			{ SDL_SCANCODE_F6,				{ std::make_pair (6, 4) } }, // = CODE
			{ SDL_SCANCODE_CAPSLOCK,		{ std::make_pair (6, 3) } }, // = CAPS
			{ SDL_SCANCODE_LCTRL,			{ std::make_pair (6, 2) } }, // = GRAPH
			{ SDL_SCANCODE_RCTRL,			{ std::make_pair (6, 1) } }, // = CTRL
			{ SDL_SCANCODE_LSHIFT,			{ std::make_pair (6, 0) } }, // = SHIFT
			{ SDL_SCANCODE_RSHIFT,			{ std::make_pair (6, 0) } }, // = SHIFT
			// Row 7
			{ SDL_SCANCODE_RETURN,			{ std::make_pair (7, 7) } },
			{ SDL_SCANCODE_KP_ENTER,		{ std::make_pair (7, 7) } },
			{ SDL_SCANCODE_PAGEUP,			{ std::make_pair (7, 6) } }, // = SELECT
			{ SDL_SCANCODE_BACKSPACE,		{ std::make_pair (7, 5) } }, // Backspace
			{ SDL_SCANCODE_END,				{ std::make_pair (7, 4) } }, // = STOP
			{ SDL_SCANCODE_TAB,				{ std::make_pair (7, 3) } },
			{ SDL_SCANCODE_ESCAPE,			{ std::make_pair (7, 2) } },
			{ SDL_SCANCODE_F5,				{ std::make_pair (7, 1) } },
			{ SDL_SCANCODE_F4,				{ std::make_pair (7, 0) } },
			// Row 8
			{ SDL_SCANCODE_RIGHT,			{ std::make_pair (8, 7) } },
			{ SDL_SCANCODE_DOWN,			{ std::make_pair (8, 6) } },
			{ SDL_SCANCODE_UP,				{ std::make_pair (8, 5) } },
			{ SDL_SCANCODE_LEFT,			{ std::make_pair (8, 4) } },
			{ SDL_SCANCODE_DELETE,			{ std::make_pair (8, 3) } },
			{ SDL_SCANCODE_INSERT,			{ std::make_pair (8, 2) } },
			{ SDL_SCANCODE_HOME,			{ std::make_pair (8, 1) } },
			{ SDL_SCANCODE_SPACE,			{ std::make_pair (8, 0) } }
		}));
}

// ---
const std::map <char, MCHEmul::Strings> MSX::MSXModel::createTypewriterSpecialKeys (const std::string& lang) const
{
	// By default any language uses the same conversion...
	return (std::map <char, MCHEmul::Strings> ({
		{ '\n',	{ "RETURN" } },
		{ ' ',	{ "SPACE" } },
		{ '!',	{ "LSHIFT+1" } },
		{ '@',	{ "LSHIFT+2" } },
		{ '#',	{ "LSHIFT+3" } },
		{ '$',	{ "LSHIFT+4" } },
		{ '%',	{ "LSHIFT+5" } },
		{ '^',	{ "LSHIFT+6" } },
		{ '&',	{ "LSHIFT+7" } },
		{ '*',	{ "LSHIFT+8" } },
		{ '(',	{ "LSHIFT+9" } },
		{ ')',	{ "LSHIFT+0" } },
		{ '-',	{ "-" } },
		{ '_',	{ "LSHIFT+-" } },
		{ '=',	{ "=" } },
		{ '+',	{ "LSHIFT+=" } },
		{ '[',	{ "[" } },
		{ '{',	{ "LSHIFT+[" } },
		{ ']',	{ "]" } },
		{ '}',	{ "LSHIFT+]" } },
		{ ';',	{ ";" } },
		{ ':',	{ "LSHIFT+;" } },
		{ '\xB4',	{ "APOSTROPHE" } },
		{ '\"',		{ "LSHIFT+APOSTROPHE" } },
		{ '\\',	{ "\\" } },
		{ '|',	{ "LSHIFT+\\" } },
		{ ',',	{ "," } },
		{ '<',	{ "LSHIFT+," } },
		{ '.',	{ "." } },
		{ '>',	{ "LSHIFT+." } },
		{ '/',	{ "/" } },
		{ '?',	{ "LSHIFT+/" } }
	}));
}

// ---
MCHEmul::Memory::Content MSX::MSXModel::memoryContent () const
{
	// There might be up to 4 slots and 4 subslots of 64k each in the memory of the MSX.
	// In that slots different things might connected: A cartridge, a disk, RAM...
	// And only one thing at the same time in each slot and subslot, if any...
	// By default the basic set will consider a empty zone very slot/subslot in every different page,
	// with the exception of the pages 0 & 1, slot 0, subslot 0 that is filled with the ROM
	// and the page 3, slot 0, subslot 0 that is filled with RAM.

	// The physical elements for all the 16 slots possible...
	// ROM is only, initially, at the slot 0, page 0 & 1.
	MCHEmul::PhysicalStorage* ROM_SLOT0 = new MCHEmul::PhysicalStorage (MSX::Memory::_ROM_SET,
			MCHEmul::PhysicalStorage::Type::_ROM, 0x8000);  // 32k
	std::vector <MCHEmul::PhysicalStorage*> RAM_SLOTS;
	for (int i = 0; i < 16; i++) // 4 slots, 4 subslots each...one after other...
		RAM_SLOTS.push_back (new MCHEmul::PhysicalStorage (MSX::Memory::_RAM_SET + i,
			MCHEmul::PhysicalStorage::Type::_RAM, 0x10000)); // 64k each...

	// The map of phisical storages, used later...
	MCHEmul::PhysicalStorages storages;
	storages.insert (MCHEmul::PhysicalStorages::value_type (MSX::Memory::_ROM_SET, ROM_SLOT0));
	for (int i = 0; i < 16; i++) // Remember, that 4 slots, 4 subslots each...one after other...
		storages.insert (MCHEmul::PhysicalStorages::value_type
			(MSX::Memory::_RAM_SET + i, RAM_SLOTS [(size_t) i]));

	// Now the subsets...
	// The basic subsets in the slot0 and subslot 0...
	// The slot 0, subslot 0 BIOS subset is ROM, that is in the pages 0 & 1 of the slot 0, subslot 0...
	MCHEmul::PhysicalStorageSubset* ROMBIOS_0 =
		new MCHEmul::PhysicalStorageSubset (MSX::Memory::_ROMBIOS_SUBSET_0, ROM_SLOT0,
			0x0000, MCHEmul::Address ({ 0x00, 0x00 }, false), 0x4000); // 16k (LOW)
	ROMBIOS_0 -> setName ("Page 0,Slot 0,Subslot 0:ROM BIOS LOW");
	MCHEmul::PhysicalStorageSubset* ROMBIOS_1 =
		new MCHEmul::PhysicalStorageSubset (MSX::Memory::_ROMBIOS_SUBSET_1, ROM_SLOT0,
			0x4000, MCHEmul::Address ({ 0x00, 0x40 }, false), 0x4000); // 16k (HIGH)
	ROMBIOS_1 -> setName ("Page 1,Slot 0,Subslot 0:ROM BIOS HIGH");
	// An empty subset of 16k in the page 2 of the slot 0, subslot 0
	MCHEmul::EmptyPhysicalStorageSubset* ERAMB2_SLOT0SUBSLOT0 =
		new MCHEmul::EmptyPhysicalStorageSubset (MSX::Memory::_ERAM16KSLOT0SUBSLOT0_SUBSET, MCHEmul::UByte::_0, RAM_SLOTS [0],
			0x8000, MCHEmul::Address ({ 0x00, 0x80 }, false), 0x4000); // 16k
	ERAMB2_SLOT0SUBSLOT0 -> setName ("Page 2,Slot 0,Subslot 0:RAM Empty 16k");
	// The basic subset of 16k in the page 3 of the slot 0, subslot 0
	// The last page handles the secondary slot register when the slot is expanded.
	MCHEmul::PhysicalStorageSubset* RAMB3_SLOT0SUBSLOT0 =
		new MSX::LastPagePhysicalStorageSubset (MSX::Memory::_RAM16KSLOT0SUBSLOT0_SUBSET, RAM_SLOTS [0],
			0xc000, MCHEmul::Address ({ 0x00, 0xc0 }, false), 0x4000); // 16K
	RAMB3_SLOT0SUBSLOT0 -> setName ("Page 3,Slot 0,Subslot 0:RAM 16k");

	// The rest of the memory is created with empty subsets...
	// It is needed to create 12 subslots (remaining of the first slot) +
	// 3 (remaining primary slots) * 4 (subslots each) * 4 (pages each) = 60 empty subsets of 16k each...
	// The rest of the 16 blocks in any slot and subslot are empty...
	std::vector <MCHEmul::PhysicalStorageSubset*> ERAMB_SLOTSSUBSLOTS;
	for (int i = 4 /** The first 4 (0,1,2,3) have already been created. */;
			i < (4 << 4); i++) // 4 slots, 4 subslots each, but staring from the slot 0, sublot 1 (=4)
	{
		int mId = // Number from
			MSX::Memory::_SLOTSUBSLOTBASE_SUBSET + ((i / 16) * 100) /** Slot: From 0 to 3 * 100. */ +
			(((i % 16) / 4) * 10) + /** Subslot: From 0 to 3 * 10. */
			(i % 4); /** Page: From 0 to 3. */
		MCHEmul::Address add (2, 0x0000 + ((i % 4) << 14 /** Multiply by 16. */));
		MCHEmul::PhysicalStorageSubset* empty = nullptr;
		if (add.value () == 0xc000)
			empty = new MSX::EmptyPhysicalStorageLastPageSubset
				(mId, MCHEmul::UByte::_0, RAM_SLOTS [(size_t) (i / 16)],
				 add.value (), add, 0x4000);
		else
			empty = new MCHEmul::EmptyPhysicalStorageSubset
				(mId, MCHEmul::UByte::_0, RAM_SLOTS [(size_t) (i / 16)],
				 add.value (), add, 0x4000);
		ERAMB_SLOTSSUBSLOTS.emplace_back (empty);
		empty -> setName (
			"Page " + std::to_string (i % 4) +
			",Slot " + std::to_string (i >> 4) +
			",Subslot " + std::to_string ((i % 16) / 4) +
			":RAM Empty 16k" + ((add.value () == 0xc000) ? " (last page)" : ""));
	}

	// The view from the CPU...
	MCHEmul::PhysicalStorageSubsets allsubsets;
	allsubsets.insert (MCHEmul::PhysicalStorageSubsets::value_type
		(MSX::Memory::_ROMBIOS_SUBSET_0, ROMBIOS_0));
	allsubsets.insert (MCHEmul::PhysicalStorageSubsets::value_type
		(MSX::Memory::_ROMBIOS_SUBSET_1, ROMBIOS_1));
	allsubsets.insert (MCHEmul::PhysicalStorageSubsets::value_type
		(MSX::Memory::_ERAM16KSLOT0SUBSLOT0_SUBSET, ERAMB2_SLOT0SUBSLOT0));
	allsubsets.insert (MCHEmul::PhysicalStorageSubsets::value_type
		(MSX::Memory::_RAM16KSLOT0SUBSLOT0_SUBSET, RAMB3_SLOT0SUBSLOT0)); // It will be active one...
	for (int i = 4; i < (4 << 4); i++)
		allsubsets.insert (MCHEmul::PhysicalStorageSubsets::value_type
			(MSX::Memory::_SLOTSUBSLOTBASE_SUBSET + ((i / 16) * 100) + (((i % 16) / 4) * 10) + (i % 4),
				ERAMB_SLOTSSUBSLOTS [(size_t) (i - 4)]));
	MCHEmul::MemoryView* cpuView = new MCHEmul::MemoryView (MSX::Memory::_CPU_VIEW, allsubsets);

	// ...and finally the memory that is the result...
	MCHEmul::Memory::Content result;
	result._physicalStorages = storages;
	result._subsets = allsubsets;
	result._views = MCHEmul::MemoryViews (
		{ { MSX::Memory::_CPU_VIEW, cpuView } });

	return (result);
}

// ---
MCHEmul::Attributes MSX::MSXStdModel::attributes () const
{
	MCHEmul::Attributes attrs
		({
			{ "Manufacturer", "MSX" },
			{ "Generation", "MSX1" },
			{ "Visual System", "PAL" }, // Always PAL...
			{ "Clock Speed", std::to_string (clockSpeed ()) + " Hz" },
			{ "Name", "MSX Standard" },
			{ "Year", "1980" } });

	return (attrs);
}

// ---
MSX::VDP* MSX::MSXStdModel::createVDP () const
{
	// The standard model is always PAL and based on a Texas Instruments basic chip...
	// Notice that VDP doesn't own the graphical chip behind...
	return (new MSX::VDP_TMS99xxFamily
		(new TEXASINSTRUMENTS::TMS9929A
			(nullptr /** Created internally. */, 3 /** 3 times quicked than CPU = 10,74MHz */, FZ80::INTInterrupt::_ID)));
}

// ---
MSX::PSG* MSX::MSXStdModel::createPSG () const
{
	// The standard model is based on the General Instruments AY-3-8910 chip...
	return (new MSX::PSG_AY38910
		(new MSX::AY38910
			(nullptr /** to create the internal ones. */,
			 new GENERALINSTRUMENTS::AY38910SimpleLibWrapper
				(clockSpeed () >> 1 /** Half speed. */, GENERALINSTRUMENTS::AY38910::_SOUNDSAMPLINGCLOCK))));
}

// ---
bool MSX::MSXStdModel::loadROMOverForLanguage (MCHEmul::PhysicalStorage* fs,
	const std::string& lang)
{
	bool result = true;

	// The standard version is like the SVI728 in English...
	result &= fs -> loadInto ("./bios/svi728_basic-bios_ENG.rom");

	return (result);
}

// ---
void MSX::MSXStdModel::configureMemory (MSX::Memory* m, unsigned int cfg)
{
	assert (m != nullptr);

	// Start with all pages disabled, including empty pages in other slots.
	m -> desactivateAllMemoryElements ();
	// ...and only the basic elements are connected...
	m -> connectMemoryElements ({
		MSX::Memory::_ROMBIOS_SUBSET_0,
		MSX::Memory::_ROMBIOS_SUBSET_1,
		MSX::Memory::_RAM16KSLOT0SUBSLOT0_SUBSET });
}

// ---
MSX::VDP* MSX::MSX1Model::createVDP () const
{
	return ((visualSystem () == MSX::MSXModel::VisualSystem::_PAL)
			? (MSX::VDP*) new MSX::VDP_TMS99xxFamily
				(new TEXASINSTRUMENTS::TMS9929A
					(nullptr /** Created internally. */, 3 /** 2 times quicker than CPU = 10,74MHz */,
						FZ80::INTInterrupt::_ID /** INT. */))
			: (MSX::VDP*) new MSX::VDP_TMS99xxFamily
				(new TEXASINSTRUMENTS::TMS9918A
					(nullptr /** Created internally. */, 3 /** 2 times quicker than CPU = 10,74MHz */,
						FZ80::INTInterrupt::_ID /** INT. */)));
}

// ---
MSX::PSG* MSX::MSX1Model::createPSG () const
{
	// The standard model is based on the General Instruments AY-3-8910 chip...
	return (new MSX::PSG_AY38910
		(new MSX::AY38910
			(nullptr /** to create the internal ones. */,
			 new GENERALINSTRUMENTS::AY38910SimpleLibWrapper
				(clockSpeed () >> 1 /** Half speed. */, GENERALINSTRUMENTS::AY38910::_SOUNDSAMPLINGCLOCK))));
}

// ---
MCHEmul::Attributes MSX::SVI728::attributes () const
{
	MCHEmul::Attributes attrs
		({
			{ "Manufacturer", "SpectraVideo" },
			{ "Generation", "MSX1" },
			{ "Visual System", (visualSystem () == MSX::MSXModel::VisualSystem::_PAL) ? "PAL" : "NTSC" },
			{ "Clock Speed", std::to_string (clockSpeed ()) + " Hz" },
			{ "Name", "MSX SpectraVideo 728" },
			{ "Year", "1980" } });

	return (attrs);
}

// ---
MSX::InputOSSystem::KeystrockesMap MSX::SVI728::createKeystrockesMap
	(const std::string& lang) const
{
	MSX::InputOSSystem::KeystrockesMap result =
		MSX::MSX1Model::createKeystrockesMap (lang);

	// The SVI728 includes a numeric keypad.
	result.insert (
		{
			// Row 9
			{ SDL_SCANCODE_KP_4,			{ std::make_pair (9, 7) } },
			{ SDL_SCANCODE_KP_3,			{ std::make_pair (9, 6) } },
			{ SDL_SCANCODE_KP_2,			{ std::make_pair (9, 5) } },
			{ SDL_SCANCODE_KP_1,			{ std::make_pair (9, 4) } },
			{ SDL_SCANCODE_KP_0,			{ std::make_pair (9, 3) } },
			{ SDL_SCANCODE_KP_DIVIDE,		{ std::make_pair (9, 2) } },
			{ SDL_SCANCODE_KP_PLUS,			{ std::make_pair (9, 1) } },
			{ SDL_SCANCODE_KP_MULTIPLY,		{ std::make_pair (9, 0) } },
			// Row 10
			{ SDL_SCANCODE_KP_PERIOD,		{ std::make_pair (10, 7) } },
			{ SDL_SCANCODE_KP_COMMA,		{ std::make_pair (10, 6) } },
			{ SDL_SCANCODE_KP_MINUS,		{ std::make_pair (10, 5) } },
			{ SDL_SCANCODE_KP_9,			{ std::make_pair (10, 4) } },
			{ SDL_SCANCODE_KP_8,			{ std::make_pair (10, 3) } },
			{ SDL_SCANCODE_KP_7,			{ std::make_pair (10, 2) } },
			{ SDL_SCANCODE_KP_6,			{ std::make_pair (10, 1) } },
			{ SDL_SCANCODE_KP_5,			{ std::make_pair (10, 0) } }
		});

	return (result);
}

// ---
const std::map <char, MCHEmul::Strings> MSX::SVI728::createTypewriterSpecialKeys
	(const std::string& lang) const
{
	std::map <char, MCHEmul::Strings> result =
		MSX::MSX1Model::createTypewriterSpecialKeys (lang);

	if (lang == "ESP")
	{
		// The Spanish BIOS reads semicolon and colon from row 2, bit 1.
		result [';'] = MCHEmul::Strings { "`" };
		result [':'] = MCHEmul::Strings { "LSHIFT+`" };
	}

	return (result);
}

// ---
MCHEmul::Memory::Content MSX::SVI728::memoryContent (unsigned int cfg) const
{
	MCHEmul::Memory::Content result = MSX::MSXModel::memoryContent ();
	MCHEmul::MemoryView*& cpuView = result._views.find (MSX::Memory::_CPU_VIEW) -> second;

	delete cpuView;

	for (int slot = 0; slot <= (cfg == 1 ? 2 : 1); slot++)
	{
		MCHEmul::PhysicalStorage* storage = result._physicalStorages.find (
			slot == 0 ? MSX::Memory::_ROM_SET : MSX::Memory::_RAM_SET + slot) -> second;

		for (int page = (slot == 0 ? 2 : 0); page < 4; page++)
		{
			int id = MSX::Memory::_SLOTSUBSLOTBASE_SUBSET + (slot * 100) + page;
			size_t address = (size_t) (page * 0x4000);
			size_t offset = (slot == 0 ? address - 0x8000 : address);

			MCHEmul::PhysicalStorageSubset*& subset = result._subsets.find (id) -> second;
			delete subset;

			subset = (page == 3)
				? new MSX::LastPagePhysicalStorageSubset (
					id, storage, offset, MCHEmul::Address (2, address), 0x4000)
				: new MCHEmul::PhysicalStorageSubset (
					id, storage, offset, MCHEmul::Address (2, address), 0x4000);
			subset -> setName ("Page " + std::to_string (page) +
				",Slot " + std::to_string (slot) + ",Subslot 0:" +
				(slot == 0 ? "ROM BIOS Mirror" : "RAM 16K"));
		}
	}

	cpuView = new MCHEmul::MemoryView (MSX::Memory::_CPU_VIEW, result._subsets);

	return (result);
}

// ---
bool MSX::SVI728::loadROMOverForLanguage (MCHEmul::PhysicalStorage* fs,
	const std::string& lang)
{
	bool result = true;

	// Select the version of the ROM to load....
	std::string ROMFILE = "./bios/svi728_basic-bios_ENG.rom";
	if (lang == "ENG")		ROMFILE = "./bios/svi728_basic-bios_ENG.rom";
	else if (lang == "ESP")	ROMFILE = "./bios/svi728_basic-bios_ESP.rom";
	else result = false;

	result &= fs -> loadInto (ROMFILE);

	return (result);
}

// ---
void MSX::SVI728::configureMemory (MSX::Memory* m, unsigned int)
{
	assert (m != nullptr);

	m -> desactivateAllMemoryElements ();
	m -> connectMemoryElements ({
		MSX::Memory::_ROMBIOS_SUBSET_0,
		MSX::Memory::_ROMBIOS_SUBSET_1,
		MSX::Memory::_SLOT1SUBSLOT0BASE_SUBSET,
		MSX::Memory::_SLOT1SUBSLOT0BASE_SUBSET + 1,
		MSX::Memory::_SLOT1SUBSLOT0BASE_SUBSET + 2,
		MSX::Memory::_SLOT1SUBSLOT0BASE_SUBSET + 3 });
}

// ---
MCHEmul::Attributes MSX::SVI738::attributes () const
{
	MCHEmul::Attributes attrs
		({
			{ "Manufacturer", "SpectraVideo" },
			{ "Generation", "MSX2" },
			{ "Visual System", (visualSystem () == MSX::MSXModel::VisualSystem::_PAL) ? "PAL" : "NTSC" },
			{ "Clock Speed", std::to_string (clockSpeed ()) + " Hz" },
			{ "Name", "MSX SpectraVideo 738" },
			{ "Year", "1982" } });

	return (attrs);
}

// ---
MSX::VDP* MSX::SVI738::createVDP () const
{
	// TODO

	return (nullptr);
}

// ---
MSX::PSG* MSX::SVI738::createPSG () const
{
	// TODO

	return (nullptr);
}

// ---
MCHEmul::Chips MSX::SVI738::createChips () const
{
	MCHEmul::Chips result = std::move (MSX::MSXModel::createChips ());

	// TODO

	return (result);
}

// ---
MCHEmul::IODevices MSX::SVI738::createIODevices (const std::string& lang, void* nativeWindow) const
{
	MCHEmul::IODevices result = std::move (MSX::MSXModel::createIODevices (lang, nativeWindow));

	// TODO

	return (result);
}

// ---
MSX::InputOSSystem::KeystrockesMap MSX::SVI738::createKeystrockesMap (const std::string& lang) const
{
	MSX::InputOSSystem::KeystrockesMap result = std::move (MSX::MSX1Model::createKeystrockesMap (lang));

	// TODO

	return (result);
}

// ---
MCHEmul::Memory::Content MSX::SVI738::memoryContent () const
{
	MCHEmul::Memory::Content result = std::move (MSX::MSXModel::memoryContent ());

	// TODO

	return (result);
}

// ---
bool MSX::SVI738::loadROMOverForLanguage (MCHEmul::PhysicalStorage* fs,
	const std::string& lang)
{
	bool result = true;

	// Select the version of the ROM to load....
	std::string ROMFILE = "./svi738_basic-bios_ENG.rom";
	if (lang == "ENG")		ROMFILE = "./bios/svi738_basic-bios_ENG.rom";
	else if (lang == "DEU")	ROMFILE = "./bios/svi738_basic-bios_DEU.rom";
	else if (lang == "SEW") ROMFILE = "./bios/svi738_basic-bios_SEW.rom";
	else result = false;

	result &= fs -> loadInto (ROMFILE);

	return (result);
}

// ---
void MSX::SVI738::configureMemory (MSX::Memory* m, unsigned int cfg)
{
	assert (m != nullptr);

	// Start with all pages disabled, including empty pages in other slots.
	m -> desactivateAllMemoryElements ();
	// ...and only the basic elements are connected...
	m -> connectMemoryElements ({
		MSX::Memory::_ROMBIOS_SUBSET_0,
		MSX::Memory::_ROMBIOS_SUBSET_1,
		MSX::Memory::_RAM16KSLOT0SUBSLOT0_SUBSET });
}

// ---
MCHEmul::Attributes MSX::SonyHB10P::attributes () const
{
	MCHEmul::Attributes attrs
		({
			{ "Manufacturer", "Sony" },
			{ "Generation", "MSX1" },
			{ "Visual System", (visualSystem () == MSX::MSXModel::VisualSystem::_PAL) ? "PAL" : "NTSC" },
			{ "Clock Speed", std::to_string (clockSpeed ()) + " Hz" },
			{ "Name", "MSX SonyHB10P" },
			{ "Year", "1985/1986" } });

	return (attrs);
}

// ---
bool MSX::SonyHB10P::loadROMOverForLanguage (MCHEmul::PhysicalStorage* fs,
	const std::string& lang)
{
	bool result = true;

	// Select the version of the ROM to load....
	std::string ROMFILE = "./bios/sonyhb10p_basic-bios_ENG.rom";

	result &= fs -> loadInto (ROMFILE);

	return (result);
}

// ---
void MSX::SonyHB10P::configureMemory (MSX::Memory* m, unsigned int cfg)
{
	assert (m != nullptr);

	// Start with all pages disabled, including empty pages in other slots.
	m -> desactivateAllMemoryElements ();
	// ...and only the basic elements are connected...
	m -> connectMemoryElements ({
		MSX::Memory::_ROMBIOS_SUBSET_0,
		MSX::Memory::_ROMBIOS_SUBSET_1,
		MSX::Memory::_RAM16KSLOT0SUBSLOT0_SUBSET });
}

// ---
MCHEmul::Attributes MSX::PhilipsVG8010::attributes () const
{
	MCHEmul::Attributes attrs
		({
			{ "Manufacturer", "Philips" },
			{ "Generation", "MSX1" },
			{ "Visual System", (visualSystem () == MSX::MSXModel::VisualSystem::_PAL) ? "PAL" : "NTSC" },
			{ "Clock Speed", std::to_string (clockSpeed ()) + " Hz" },
			{ "Name", "MSX PhilipsVG8010" },
			{ "Year", "1985/1986" } });

	return (attrs);
}

// ---
MSX::InputOSSystem::KeystrockesMap MSX::PhilipsVG8010::createKeystrockesMap
	(const std::string& lang) const
{
	MSX::InputOSSystem::KeystrockesMap result =
		MSX::MSX1Model::createKeystrockesMap (lang);

	// Both VG8010 keyboards share the physical positions of rows 0 to 5.
	// The BIOS translates these positions according to the keyboard layout.
	// Row 0
	result [SDL_SCANCODE_B]             = { std::make_pair (0, 7) };
	result [SDL_SCANCODE_L]             = { std::make_pair (0, 6) };
	result [SDL_SCANCODE_PAGEDOWN]      = { std::make_pair (0, 5) };
	result [SDL_SCANCODE_BACKSLASH]     = { std::make_pair (0, 4) };
	result [SDL_SCANCODE_1]             = { std::make_pair (0, 3) };
	result [SDL_SCANCODE_S]             = { std::make_pair (0, 2) };
	result [SDL_SCANCODE_X]             = { std::make_pair (0, 1) };
	result [SDL_SCANCODE_COMMA]         = { std::make_pair (0, 0) };

	// Row 1
	result [SDL_SCANCODE_V]             = { std::make_pair (1, 7) };
	result [SDL_SCANCODE_J]             = { std::make_pair (1, 6) };
	result [SDL_SCANCODE_EQUALS]        = { std::make_pair (1, 5) };
	result [SDL_SCANCODE_GRAVE]         = { std::make_pair (1, 4) };
	result [SDL_SCANCODE_Q]             = { std::make_pair (1, 3) };
	result [SDL_SCANCODE_A]             = { std::make_pair (1, 2) };
	result [SDL_SCANCODE_C]             = { std::make_pair (1, 1) };
	result [SDL_SCANCODE_N]             = { std::make_pair (1, 0) };

	// Row 2
	result [SDL_SCANCODE_G]             = { std::make_pair (2, 7) };
	result [SDL_SCANCODE_8]             = { std::make_pair (2, 6) };
	result [SDL_SCANCODE_0]             = { std::make_pair (2, 5) };
	result [SDL_SCANCODE_RIGHTBRACKET]  = { std::make_pair (2, 4) };
	result [SDL_SCANCODE_W]             = { std::make_pair (2, 3) };
	result [SDL_SCANCODE_F]             = { std::make_pair (2, 2) };
	result [SDL_SCANCODE_Z]             = { std::make_pair (2, 1) };
	result [SDL_SCANCODE_M]             = { std::make_pair (2, 0) };

	// Row 3
	result [SDL_SCANCODE_T]             = { std::make_pair (3, 7) };
	result [SDL_SCANCODE_I]             = { std::make_pair (3, 6) };
	result [SDL_SCANCODE_MINUS]         = { std::make_pair (3, 5) };
	result [SDL_SCANCODE_SEMICOLON]     = { std::make_pair (3, 4) };
	result [SDL_SCANCODE_2]             = { std::make_pair (3, 3) };
	result [SDL_SCANCODE_D]             = { std::make_pair (3, 2) };
	result [SDL_SCANCODE_U]             = { std::make_pair (3, 1) };
	result [SDL_SCANCODE_SLASH]         = { std::make_pair (3, 0) };

	// Row 4
	result [SDL_SCANCODE_6]             = { std::make_pair (4, 7) };
	result [SDL_SCANCODE_K]             = { std::make_pair (4, 6) };
	result [SDL_SCANCODE_P]             = { std::make_pair (4, 5) };
	result [SDL_SCANCODE_APOSTROPHE]    = { std::make_pair (4, 4) };
	result [SDL_SCANCODE_3]             = { std::make_pair (4, 3) };
	result [SDL_SCANCODE_R]             = { std::make_pair (4, 2) };
	result [SDL_SCANCODE_7]             = { std::make_pair (4, 1) };
	result [SDL_SCANCODE_H]             = { std::make_pair (4, 0) };

	// Row 5
	result [SDL_SCANCODE_5]             = { std::make_pair (5, 7) };
	result [SDL_SCANCODE_O]             = { std::make_pair (5, 6) };
	result [SDL_SCANCODE_9]             = { std::make_pair (5, 5) };
	result [SDL_SCANCODE_LEFTBRACKET]   = { std::make_pair (5, 4) };
	result [SDL_SCANCODE_4]             = { std::make_pair (5, 3) };
	result [SDL_SCANCODE_E]             = { std::make_pair (5, 2) };
	result [SDL_SCANCODE_Y]             = { std::make_pair (5, 1) };
	result [SDL_SCANCODE_PERIOD]        = { std::make_pair (5, 0) };

	return (result);
}

// ---
const std::map <char, MCHEmul::Strings> MSX::PhilipsVG8010::createTypewriterSpecialKeys
	(const std::string& lang) const
{
	if (lang != "FRA")
	{
		std::map <char, MCHEmul::Strings> result =
			MSX::MSX1Model::createTypewriterSpecialKeys (lang);

		result ['\''] = MCHEmul::Strings { "APOSTROPHE" };
		result ['`'] = MCHEmul::Strings { "`" };
		result ['~'] = MCHEmul::Strings { "LSHIFT+`" };

		return (result);
	}

	// French AZERTY keyboard.
	return (std::map <char, MCHEmul::Strings> ({
		{ '\n',	{ "RETURN" } },
		{ ' ',	{ "SPACE" } },

		// Letters with a different physical position.
		{ 'a',	{ "Q" } },
		{ 'A',	{ "LSHIFT+Q" } },
		{ 'q',	{ "A" } },
		{ 'Q',	{ "LSHIFT+A" } },
		{ 'z',	{ "W" } },
		{ 'Z',	{ "LSHIFT+W" } },
		{ 'w',	{ "Z" } },
		{ 'W',	{ "LSHIFT+Z" } },
		{ 'm',	{ ";" } },
		{ 'M',	{ "LSHIFT+;" } },

		// Numbers require SHIFT.
		{ '0',	{ "LSHIFT+0" } },
		{ '1',	{ "LSHIFT+1" } },
		{ '2',	{ "LSHIFT+2" } },
		{ '3',	{ "LSHIFT+3" } },
		{ '4',	{ "LSHIFT+4" } },
		{ '5',	{ "LSHIFT+5" } },
		{ '6',	{ "LSHIFT+6" } },
		{ '7',	{ "LSHIFT+7" } },
		{ '8',	{ "LSHIFT+8" } },
		{ '9',	{ "LSHIFT+9" } },

		// Special characters.
		{ '&',	{ "1" } },
		{ '"',	{ "3" } },
		{ '\'',	{ "4" } },
		{ '(',	{ "5" } },
		{ '!',	{ "8" } },
		{ ')',	{ "-" } },
		{ '-',	{ "=" } },
		{ '_',	{ "LSHIFT+=" } },
		{ '#',	{ "`" } },
		{ '$',	{ "]" } },
		{ '*',	{ "LSHIFT+]" } },
		{ '%',	{ "LSHIFT+APOSTROPHE" } },
		{ '<',	{ "\\" } },
		{ '>',	{ "LSHIFT+\\" } },
		{ ',',	{ "M" } },
		{ '?',	{ "LSHIFT+M" } },
		{ ';',	{ "," } },
		{ '.',	{ "LSHIFT+," } },
		{ ':',	{ "." } },
		{ '/',	{ "LSHIFT+." } },
		{ '=',	{ "/" } },
		{ '+',	{ "LSHIFT+/" } }
	}));
}

// ---
bool MSX::PhilipsVG8010::loadROMOverForLanguage (MCHEmul::PhysicalStorage* fs,
	const std::string& lang)
{
	bool result = true;

	// Select the version of the ROM to load....
	std::string ROMFILE = "./bios/philipsvg8010_basic-bios_ENG.rom";
	if (lang == "ENG")		ROMFILE = "./bios/philipsvg8010_basic-bios_ENG.rom";
	else if (lang == "FRA") ROMFILE = "./bios/philipsvg8010_basic-bios_FRA.rom";

	result &= fs -> loadInto (ROMFILE);

	return (result);
}

// ---
void MSX::PhilipsVG8010::configureMemory (MSX::Memory* m, unsigned int cfg)
{
	assert (m != nullptr);

	// Start with all pages disabled, including empty pages in other slots.
	m -> desactivateAllMemoryElements ();
	// ...and only the basic elements are connected...
	m -> connectMemoryElements ({
		MSX::Memory::_ROMBIOS_SUBSET_0,
		MSX::Memory::_ROMBIOS_SUBSET_1,
		_RAMB216KSLOT0SUBSLOT0_SUBSET,
		MSX::Memory::_RAM16KSLOT0SUBSLOT0_SUBSET });
}

//  ---
MCHEmul::Memory::Content MSX::PhilipsVG8010::memoryContent () const
{
	MCHEmul::Memory::Content result = std::move (MSX::MSXModel::memoryContent ());

	// In this computer has 32K RAM in the slot 0, subslot 0, page 2-3...
	// 16 are already created in parent class, and additional 16K are added in page 2

	// Remove the default 16k RAM in the slot 0, subslot 0, page 2...
	// ...that is comming from the MSXModel::memoryContent ()...
	result._subsets.erase (MSX::Memory::_ERAM16KSLOT0SUBSLOT0_SUBSET);
	// ...also in the CPU view...
	MCHEmul::MemoryView* CPUView =
		(*result._views.find (MSX::Memory::_CPU_VIEW)).second;
	CPUView -> removeSubSet (MSX::Memory::_ERAM16KSLOT0SUBSLOT0_SUBSET);

	// Creates the 16K Additional RAM in page 2...
	MCHEmul::PhysicalStorage* rS0S0 = (*result._physicalStorages.find (MSX::Memory::_RAM_SET)).second;
	MCHEmul::PhysicalStorageSubset* RAMB2_SLOT0SUBSLOT0 =
		new MCHEmul::PhysicalStorageSubset (_RAMB216KSLOT0SUBSLOT0_SUBSET, rS0S0,
			0x8000, MCHEmul::Address ({ 0x00, 0x80 }, false), 0x4000); // 16K
	RAMB2_SLOT0SUBSLOT0 -> setName ("Page 2,Slot 0,Subslot 0:RAM 16K");
	// That is added to the content...
	result._subsets.insert (MCHEmul::PhysicalStorageSubsets::value_type
		(_RAMB216KSLOT0SUBSLOT0_SUBSET, RAMB2_SLOT0SUBSLOT0));
	// ...and also in the CPU View (that is the only one)...
	CPUView -> addSubset (RAMB2_SLOT0SUBSLOT0);

	return (result);
}

// ---
MCHEmul::Attributes MSX::CanonV20::attributes () const
{
	MCHEmul::Attributes attrs
		({
			{ "Manufacturer", "Canon" },
			{ "Generation", "MSX1" },
			{ "Visual System", (visualSystem () == MSX::MSXModel::VisualSystem::_PAL) ? "PAL" : "NTSC" },
			{ "Clock Speed", std::to_string (clockSpeed ()) + " Hz" },
			{ "Name", "MSX CanonV20" },
			{ "Year", "1984" } });

	return (attrs);
}

// ---
bool MSX::CanonV20::loadROMOverForLanguage (MCHEmul::PhysicalStorage* fs,
	const std::string& lang)
{
	bool result = true;

	// Select the version of the ROM to load....
	std::string ROMFILE = "./bios/canonV20_basic-bios_ENG.rom";

	result &= fs -> loadInto (ROMFILE);

	return (result);
}

// ---
void MSX::CanonV20::configureMemory (MSX::Memory* m, unsigned int cfg)
{
	assert (m != nullptr);

	// Start with all pages disabled, including empty pages in other slots.
	m -> desactivateAllMemoryElements ();
	// ...and only the basic elements are connected...
	m -> connectMemoryElements ({
		MSX::Memory::_ROMBIOS_SUBSET_0,
		MSX::Memory::_ROMBIOS_SUBSET_1,
		_RAMB016KSLOT3SUBSLOT0_SUBSET, // 16k each...
		_RAMB116KSLOT3SUBSLOT0_SUBSET,
		_RAMB216KSLOT3SUBSLOT0_SUBSET,
		_RAMB316KSLOT3SUBSLOT0_SUBSET });
}

//  ---
MCHEmul::Memory::Content MSX::CanonV20::memoryContent () const
{
	MCHEmul::Memory::Content result = std::move (MSX::MSXModel::memoryContent ());

	// In this computer the 16k RAM in page 3 slot 0 subslot 0 
	// are replaced by 64k RAM in the slot 3, subslot 0

	// Gets the CPU View...
	MCHEmul::MemoryView* CPUView =
		(*result._views.find (MSX::Memory::_CPU_VIEW)).second;

	// Modifications in the slot 0...
	// Remove the default 16k RAM in the slot 0, subslot 0, page 3...
	// ...that is comming from the MSXModel::memoryContent ()...
	result._subsets.erase (MSX::Memory::_RAM16KSLOT0SUBSLOT0_SUBSET);
	CPUView -> removeSubSet (MSX::Memory::_RAM16KSLOT0SUBSLOT0_SUBSET);
	// ...and creates a EMPTY (Last) RAM in the slot 0, subslot 0, page 3 instead
	MCHEmul::PhysicalStorage* rS0S0 = (*result._physicalStorages.find (MSX::Memory::_RAM_SET)).second;
	MCHEmul::PhysicalStorageSubset* ERAMB3_SLOT0SUBSLOT0 =
		new MSX::EmptyPhysicalStorageLastPageSubset (_ERAM16KSLOT0SUBSLOT0_SUBSET, MCHEmul::UByte::_0, rS0S0,
			0xc000, MCHEmul::Address ({ 0x00, 0xc0 }, false), 0x4000); // 16K
	ERAMB3_SLOT0SUBSLOT0  -> setName ("Page 3,Slot 0,Subslot 0:RAM Empty 16k");
	// Add the new element to the subsets and to the CPU View...
	result._subsets.insert (MCHEmul::PhysicalStorageSubsets::value_type
		(_ERAM16KSLOT0SUBSLOT0_SUBSET, ERAMB3_SLOT0SUBSLOT0));
	CPUView -> addSubset (ERAMB3_SLOT0SUBSLOT0);

	// Modifications in the slot 3...
	// Removes the empty elements that are comming in the slot 3...
	// ...and also in the CPU View...
	for (size_t i = 0; i < 4; i++)
	{
		result._subsets.erase
			((int) (MSX::Memory::_SLOT3SUBSLOT0BASE_SUBSET + i));
		CPUView -> removeSubSet
			((int) (MSX::Memory::_SLOT3SUBSLOT0BASE_SUBSET + i));
	}

	// Creates the 4 pages (0,1,2,3) of 16K each in slot 3, subslot 0.
	MCHEmul::PhysicalStorage* rS3S0 = 
		(*result._physicalStorages.find (MSX::Memory::_RAM_SET + 3)).second;
	for (int i = 0; i < 4; i++)
	{
		int id = _RAMBASESLOT3SUBSLOT0_SUBSET + i;
		size_t address = (size_t) (0x4000 * i);

		MCHEmul::PhysicalStorageSubset* RAM_SLOT3SUBSLOT0 =
			(i == 3)
				? new MSX::LastPagePhysicalStorageSubset (
					id, rS3S0, address, MCHEmul::Address (2, address), 0x4000)
				: new MCHEmul::PhysicalStorageSubset (
					id, rS3S0, address, MCHEmul::Address (2, address), 0x4000);
		RAM_SLOT3SUBSLOT0 -> setName ("Page " + std::to_string ((unsigned int) i) + ",Slot 3,Subslot 0:RAM 16K");
		// That is added to the content, and to the CPU view...
		result._subsets.insert (MCHEmul::PhysicalStorageSubsets::value_type
			(id, RAM_SLOT3SUBSLOT0));
		CPUView -> addSubset (RAM_SLOT3SUBSLOT0);
	}

	return (result);
}
