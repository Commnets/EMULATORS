#include <VIC20/Cartridge.hpp>
#include <VIC20/ExpansionPort.hpp>

const MCHEmul::Attributes VIC20::Cartridge::_ATTRIBUTES =
		{ { "Name", "Commodore VIC20 Cartridge" },
		  { "Manufacturer", "Commodore Business Machines CBM" } };

// ---
VIC20::Cartridge::Cartridge ()
	: COMMODORE::ExpansionPeripheral (_ID, _ATTRIBUTES),
	  // This parameters can be changed when connecting data...
	  _dataDumped (false),
	  _memoryRef (nullptr), _memoryView (nullptr)
{
	setClassName ("Cartridge");
}

// ---
bool VIC20::Cartridge::connectData (MCHEmul::FileData* dt)
{ 
	// Older VIC20CRTGenerator files use a mixed-case, NUL-padded signature.
	const auto* crt = dynamic_cast <const COMMODORE::CRTFileData*> (dt);
	if (crt == nullptr || (crt -> _signature != "VIC20 CARTRIDGE " && crt -> _signature != "VIC20 Cartridge"))
		return (false);

	setData (std::move (dt -> asMemoryBlocks ())); 

	setDataJustLoaded ();

	_dataDumped = false;
	
	return (true); 
}

// ---
bool VIC20::Cartridge::finalize ()
{ 
	setData ({ }); // No data...
	
	return (true);
}

// ---
bool VIC20::Cartridge::simulate (MCHEmul::CPU* cpu)
{
	if (!data ()._data.empty () && dataDumped ())
		setPinStatusChanged (); // The pin status has to be notified...

	return (true);
}

// ---
void VIC20::Cartridge::dumpDataInto (VIC20::Memory* m, MCHEmul::MemoryView* mV)
{
	_memoryRef = m;
	_memoryView = mV;

	if (data ()._data.empty ())
		return; // Makes no sense to continue...

	// The structure of the memoy will depend on the type of cartridge...
	switch (type ())
	{
		// The default support all formats!
		default:
			{
				m -> setConfiguration ((unsigned char) 
					std::atoi ((*data ()._attributes.find ("TYPE")).second.c_str ()));

				// Dump the data into...
				int trush = 0; // Not useful...
				for (const auto& i : data ()._data)
				{
					size_t ct = 0;
					MCHEmul::Address a = i.startAddress ();
					for (const auto& j : i.bytes ())
					{
						MCHEmul::Address dA = a + ct++;
						m -> put (dA, j, true /** force. */);
					}
				}
			}

			break;
	}

	_dataDumped = true;
}
