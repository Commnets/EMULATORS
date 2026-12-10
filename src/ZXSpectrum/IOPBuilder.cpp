#include <ZXSpectrum/IOPBuilder.hpp>
#include <ZXSpectrum/Cartridge.hpp>
#include <ZXSpectrum/Datasette.hpp>
#include <ZXSpectrum/StdPrinter.hpp>
#include <ZXSpectrum/ZXSpectrum.hpp>

// ---
MCHEmul::IOPeripheral::Infos ZXSPECTRUM::IOPeripheralBuilder::possiblePeripherals () const
{
	MCHEmul::IOPeripheral::Infos result = 
		std::move (MCHEmul::IOPeripheralBuilder::possiblePeripherals ());

	result.emplace_back (MCHEmul::IOPeripheral::Info 
		{ MCHEmul::Typewriter::_ID, MCHEmul::Typewriter::_ATTRIBUTES });
	result.emplace_back (MCHEmul::IOPeripheral::Info 
		{ SINCLAIR::Datasette::_ID, SINCLAIR::Datasette::_ATTRIBUTES });
	result.emplace_back (MCHEmul::IOPeripheral::Info 
		{ ZXSPECTRUM::DatasetteInjection::_ID, ZXSPECTRUM::DatasetteInjection::_ATTRIBUTES });
	result.emplace_back (MCHEmul::IOPeripheral::Info 
		{ ZXSPECTRUM::ThermalPrinterSimulation::_ID, ZXSPECTRUM::ThermalPrinterSimulation::_ATTRIBUTES });

	return (result);
}

// ---
MCHEmul::IOPeripheral* ZXSPECTRUM::IOPeripheralBuilder::createPeripheral 
	(int id, MCHEmul::Computer* c, const MCHEmul::Attributes& prms) const
{
	assert (dynamic_cast <ZXSPECTRUM::SinclairZXSpectrum*> (c) != nullptr);

	MCHEmul::IOPeripheral* result = nullptr;

	if (id == MCHEmul::Typewriter::_ID)
	{
		auto* typewriter = new MCHEmul::Typewriter (4, c);
		typewriter -> setCyclesPerWaitTick (c -> cyclesPerSecond () / 100);
		result = typewriter;
	}
	else if (id == ZXSPECTRUM::Cartridge::_ID)
		result = new ZXSPECTRUM::Cartridge;
	// https://en.wikipedia.org/wiki/ZX81
	else if (id == SINCLAIR::Datasette::_ID)
		/** In the Datasette for the ZXSpectrum, every logical bit (1 or 0) is codified with a train of pulses. \n
			For both just two pulses will be needed. One with the tone "up", and the other one with the tone "down". \n
			The different between a logical 1 and a logical 0 is the duration of the that pulses. \n
			For a logical 1 the pulse "up" is 1710 T-States long and same for the pulse "down" = 0,977 ms = 1,024 kHz. \n
			For a logical 0 the pulse "up" is 855 T-States long and same for the pulse "down" = 0,488 ms = 2,048 kHz.
			Following Nyquist-Shannon's theorem, the minimum sampling frequency to reproduce 
			the signal must be double the maximum frequency minimum. so, in this case, 
			the minimum sampling frequency is 4,096 kHz = 855/2 T.States = 427 T-States \n
			However that sampling frequency will be modified accorfind with the parameters of the TZX file defining it. */
		result = new SINCLAIR::Datasette (427);
	else if (id == ZXSPECTRUM::DatasetteInjection::_ID)
		result = new ZXSPECTRUM::DatasetteInjection (static_cast <ZXSPECTRUM::SinclairZXSpectrum*> (c) -> type ());
	else if (id == ZXSPECTRUM::ThermalPrinterSimulation::_ID)
	{
		std::string pF = "Printer.txt"; // Default output file name...
		MCHEmul::MatrixPrinterEmulation* mPE = nullptr;
		std::tie (pF, mPE) = getDataPrinterFrom 
			(prms, std::make_tuple 
				(c -> asciiToCodeConverter (), // It is needed for some specific printer way...
				 ZXSPECTRUM::ThermalPrinterSimulation::_CONFIGURATION, 
				 pF, // these two last will also return...
				 mPE));
		if (mPE == nullptr) mPE = new MCHEmul::BasicMatrixPrinterEmulation 
			(c -> asciiToCodeConverter (), 32, pF); // Not usual, but just to avoid a crash later!
		result = new ZXSPECTRUM::ThermalPrinterSimulation (mPE);
	}
	else
		result = SINCLAIR::IOPeripheralBuilder::createPeripheral (id, c, prms);

	// Take care, it could be null...
	return (result);
}
