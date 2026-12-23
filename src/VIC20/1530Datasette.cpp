#include <VIC20/1530Datasette.hpp>

// ---
bool VIC20::Datasette1530::connectData (MCHEmul::FileData* dt)
{
	const auto* tap = dynamic_cast <const COMMODORE::TAPFileData*> (dt);
	if (tap == nullptr || tap -> _signature != "C64-TAPE-RAW" ||
		tap -> _computerVersion != COMMODORE::TAPFileData::_VIC20 || tap -> _version > 1)
		return (false);

	return (COMMODORE::Datasette1530::connectData (dt));
}

const COMMODORE::Datasette1530Injection::Definition 
	VIC20::Datasette1530Injection::_DEFINITION = 
{	
	// General definitions for the injection (@see Datasette1530Injection class too)...
	MCHEmul::Address ({ 0xb2 ,0x00 }, false), // Start of the tape buffer...
	MCHEmul::Address ({ 0x90, 0x00 }, false), // The casette routines use this space to track the operations and status...
	MCHEmul::Address ({ 0x93, 0x00 }, false), // 0 = Load, 1 = Verify as the same kernel rountine could do both functions...
	MCHEmul::Address ({ 0xb9, 0x00 }, false), // KERNAL secondary address used by LOAD...
	MCHEmul::Address ({ 0x9f, 0x02 }, false), // Place when temporal IRQ value are kept...
	0x0000,									  // Must the IRQ be taken into account?
	MCHEmul::Address ({ 0xc1, 0x00 }, false), // Pointer (0xc1, 0xc2) to the beginning of the RAM being loaded...
	MCHEmul::Address ({ 0xae, 0x00 }, false), // Pointer (0xae, 0xaf) to the end of the load operation...
	MCHEmul::Address ({ 0x77, 0x02 }, false), // Keyboard buffer start address...
	MCHEmul::Address ({ 0xc6, 0x00 }, false), // Number of characters in the keyboard buffer... (to simulate "run")
	// Traps...
	{	// Trap to the routine finding the right header (when "load" is done by name)...
		{ 
			COMMODORE::Datasette1530Injection::_FINDHEADERTRAP, 
			"Find Header", 
			MCHEmul::Address ({ 0xb2, 0xf7 }, false), 
			MCHEmul::Address ({ 0xb5, 0xf7 }, false),
			{ 0x20, 0xc0, 0xf8 }
		},
		// Traps to the routine to get the content of the file once it has been found...
		{ 
			COMMODORE::Datasette1530Injection::_RECEIVEDATATRAP, 
			"Receive",
			MCHEmul::Address ({ 0x0b, 0xf9 }, false), 
			MCHEmul::Address ({ 0xcf, 0xfc }, false),
			{ 0x20, 0xfb, 0xfc }
		}
	}
};
