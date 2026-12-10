#include <VIC20/IOPBuilder.hpp>
#include <VIC20/Cartridge.hpp>
#include <VIC20/1530Datasette.hpp>
#include <VIC20/StdSerialPrinter.hpp>
#include <VIC20/SerialIONotPresent.hpp>
#include <VIC20/1541Disk.hpp>
#include <VIC20/VIC20.hpp>

// ---
MCHEmul::IOPeripheral::Infos VIC20::IOPeripheralBuilder::possiblePeripherals () const
{
	MCHEmul::IOPeripheral::Infos result = 
		std::move (COMMODORE::IOPeripheralBuilder::possiblePeripherals ());

	result.emplace_back (MCHEmul::IOPeripheral::Info 
		{ MCHEmul::Typewriter::_ID, MCHEmul::Typewriter::_ATTRIBUTES });
	result.emplace_back (MCHEmul::IOPeripheral::Info 
		{ VIC20::Cartridge::_ID, VIC20::Cartridge::_ATTRIBUTES });
	result.emplace_back (MCHEmul::IOPeripheral::Info
		{ COMMODORE::Datasette1530::_ID, COMMODORE::Datasette1530::_ATTRIBUTES });
	result.emplace_back (MCHEmul::IOPeripheral::Info
		{ COMMODORE::Datasette1530Injection::_ID, COMMODORE::Datasette1530Injection::_ATTRIBUTES });
	// There might be up to 4 disk units connected...
	// but they must have different device numbers, 
	// and also different IDs in the emulation (to be able to distinguish them).
	for (int i = 0; i < 4; ++i) 
		result.emplace_back (MCHEmul::IOPeripheral::Info
			{ VIC20::Disk1541Simulation::_DEFAULTID + i, VIC20::Disk1541Simulation::_ATTRIBUTES });
	// There might be up to 2 printers connected...
	// but they must have different device numbers, 
	// and also different IDs in the emulation (to be able to distinguish them).
	for (int i = 0; i < 2; ++i)
		result.emplace_back (MCHEmul::IOPeripheral::Info
			{ VIC20::StandardSerialPrinterSimulation::_DEFAULTID + i, 
			  VIC20::StandardSerialPrinterSimulation::_ATTRIBUTES });

	return (result);
}

// ---
MCHEmul::IOPeripheral* VIC20::IOPeripheralBuilder::createPeripheral 
	(int id, MCHEmul::Computer* c, const MCHEmul::Attributes& prms) const
{
	MCHEmul::IOPeripheral* result = nullptr;

	if (id == MCHEmul::Typewriter::_ID)
	{
		auto* typewriter = new MCHEmul::Typewriter (3, c);
		typewriter -> setCyclesPerWaitTick ((c -> cyclesPerSecond () + 74) / 75);
		result = typewriter;
	}
	else if (id == VIC20::Cartridge::_ID)
		result = new VIC20::Cartridge;
	else if (id == COMMODORE::Datasette1530::_ID)
		{
			/** CN2 datasette keeps three types on short pulses in NTSC:
				long pulses = 1488Hz (672us length = 336 up & 336 down),
				medium pulses = 1953Hz (512us length),
				short pulses = 2840Hz (352us length).
				Following Fourier's signal analysis theory, the sampling ideal period must be half the shortest one,
				or said in the other way around, the sampling frequency must be double that the hightest one = 5681Hz (176us). \n
				Doing a similar calculus for PAL, the sampling frequency should be 5473,4Hz (182,7us). \n
				With TurboLoaders only short and long pulses are used, but still this definition will be useful. */
			unsigned int cR = (dynamic_cast <VIC20::CommodoreVIC20*> (c) -> visualSystem () == 
				VIC20::VisualSystem::_PAL) ? 183 : 176;
			result = new COMMODORE::Datasette1530
				(cR, new COMMODORE::Datasette1530::TAPFileFormatImplementation (cR));
		}
	else if (id == COMMODORE::Datasette1530Injection::_ID)
		/** When the routines of the kernal are "overpassed". */
		result = new VIC20::Datasette1530Injection;
	else if (id >= VIC20::Disk1541Simulation::_DEFAULTID && 
			 (id <= VIC20::Disk1541Simulation::_DEFAULTID + 3)) // There might be up to 4 disk units connected...
		{
			VIC20::CommodoreVIC20* v20 = dynamic_cast <VIC20::CommodoreVIC20*> (c);
			assert (v20 != nullptr); // it must be a vic20, but just in case...
			// There might be several units connected to the serial port with different device numbers
			// It is also possible to select the name of the output file...
			unsigned char dN = VIC20::Disk1541Simulation::_DEFAULTDEVICENUMBER;
			if (prms.size () == 1) dN = (unsigned char) std::atoi ((*prms.find ("0")).second.c_str ());
			if (VIC20::Disk1541Simulation::isDeviceNumberValid (dN)) // Only if it is valid...
				result = new VIC20::Disk1541Simulation 
					(v20 -> configuration (), c -> asciiToCodeConverter (), id, dN); // ...otherwise it will nullptr, and not created...
		}
	else if (id >= VIC20::StandardSerialPrinterSimulation::_DEFAULTID && 
			 (id <= VIC20::StandardSerialPrinterSimulation::_DEFAULTID + 1)) // 2 possible printers connected....
		{
			std::string pF = "Printer.txt"; // Default output file name...
			unsigned char dN = VIC20::StandardSerialPrinterSimulation::_DEFAULTDEVICENUMBER;
			MCHEmul::MatrixPrinterEmulation* mPE = nullptr;
			std::tie (pF, dN, mPE) = getDataPrinterFrom (prms, std::make_tuple 
				(c -> asciiToCodeConverter (), pF, dN, mPE));
			if (mPE == nullptr) mPE = new MCHEmul::BasicMatrixPrinterEmulation 
				(c -> asciiToCodeConverter (), 80, pF); // Not usual, but just to avoid a crash later!
			if (VIC20::StandardSerialPrinterSimulation::isDeviceNumberValid (dN)) // Only if it is valid...
				result = new VIC20::StandardSerialPrinterSimulation (mPE, id, dN);
			else
				delete mPE; // The emulation temporaly created has not been usedm and must be deleted!
		}
	else
		result = COMMODORE::IOPeripheralBuilder::createPeripheral (id, c, prms);

	// Take care, it could be null...
	return (result);
}
