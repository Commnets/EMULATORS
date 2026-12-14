#include <CORE/StackTypes.hpp>
#include <algorithm>
#include <CORE/FmterBuilder.hpp>
#include <CORE/Formatter.hpp>

// ---
void MCHEmul::PhysicalStorageStackSubset::initialize ()
{ 
	MCHEmul::PhysicalStorageSubset::initialize ();

	reset ();
}

// ---
MCHEmul::InfoStructure MCHEmul::PhysicalStorageStackSubset::getInfoStructure () const
{
	// Take into account that InfoClass method is invoked instead the parent one,
	// as the info from parent class is included in the informatiomn added as a subset...
	MCHEmul::InfoStructure result = std::move (MCHEmul::InfoClass::getInfoStructure ());

	// All info of the PhysicalStorageSubset is included up to a maximum of 256 bytes....
	result.add ("PhysicalStorageSubset256", 
		std::move (MCHEmul::PhysicalStorageSubset::getInfoStructure ())); // Elements limited to last 256 bytes...

	// The stack behaviour is included in the information of the stack, as this class is a subset of the memory.
	// but the fields are literealy the same, so they are not repeated here, 
	// but they are included in the information of the stack.
	// The attributes SIZE & ADDRESS are duplicated (not copied), but they are the same, so it is not a problem.
	MCHEmul::InfoStructure stackInfo = 
		std::move (MCHEmul::Stack::getInfoStructure ());
	for (const auto& i : stackInfo.attributes ())
		if (!result.existsAttribute (i.first))
			result.add (i.first, i.second); // Only when it ddoesn't exist yet!

	return (result);
}

// ---
bool MCHEmul::MemoryStack::initialize ()
{
	if (!MCHEmul::Memory::initialize ())
		return (false);

	reset ();

	return (true);
}

// ---
MCHEmul::InfoStructure MCHEmul::MemoryStack::getInfoStructure () const
{
	MCHEmul::InfoStructure result = MCHEmul::Memory::getInfoStructure ();

	// Include up to ten bytes before SP without wrapping the dump at the end of memory.
	const MCHEmul::Address sp = currentAddress ();
	const MCHEmul::Address start = sp - std::min <size_t> (sp.value (), 10);
	const size_t count = (start.value () < stackSize ())
		? std::min <size_t> (256, stackSize () - start.value ()) : 0;

	MCHEmul::InfoStructure memData;
	memData.add ("ID",		_id);
	memData.add ("NAME",	std::string ("Memory"));
	memData.add ("ADDRESS",	start);
	memData.add ("SIZE",	stackSize ());
	memData.add ("ACTIVE",	true);
	memData.add ("READ",	true);
	memData.add ("BYTES",	bytes (start, count));

	// Keep the same structure name used by the physical stack formatter.
	result.add ("PhysicalStorageSubset256", std::move (memData));

	const MCHEmul::InfoStructure stackInfo = MCHEmul::Stack::getInfoStructure ();
	for (const auto& i : stackInfo.attributes ())
		result.add (i.first, i.second);

	return (result);
}
