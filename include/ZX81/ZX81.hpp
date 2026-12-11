/** \ingroup ZX81 */
/*@{*/

/**	
 *	@file	
 *	File: ZX81.hpp \n
 *	Framework: CPU Emulators library \n
 *	Author: Ignacio Cea Fornies (EMULATORS library) \n
 *	Creation Date: 24/03/2024 \n
 *	Description: The global structure defining a ZX81 machine.
 *	Versions: 1.0 Initial
 *	Based on: https://problemkaputt.de/zxdocs.htm#zx80zx81iomap
 */

#ifndef __ZX81_ZX81__
#define __ZX81_ZX81__

#include <CORE/incs.hpp>
#include <SINCLAIR/incs.hpp>
#include <ZX81/Type.hpp>
#include <ZX81/Memory.hpp>
#include <ZX81/ULA.hpp>

namespace ZX81
{
	/** The computer. */
	class SinclairZX81 final : public SINCLAIR::Computer
	{
		public:
		enum class VisualSystem { _NTSC, _PAL };

		/** _CLOCK is the CPU clock used by this computer (3.25 MHz). \n
			_PALCLOCK and _NTSCCLOCK are legacy average-throughput estimates, currently
			unused by ZX80/ZX81 scheduling; they are not regional CPU clock frequencies. */
		static const unsigned int _CLOCK		= 3250000;	// 3.25 MHz
		static const unsigned int _PALCLOCK		= 804600;	// 0.804 MHz
		static const unsigned int _NTSCCLOCK	= 536400;	// 0.536 MHz

		SinclairZX81 (
			const MCHEmul::ASCIIToCodeConverter* cvs,
			Memory::Configuration cfg, VisualSystem vS, Type t, void* nativeWindow = nullptr);

		VisualSystem visualSystem () const
							{ return (_visualSystem); }

		Type type () const
							{ return (_type); }

		// To access the different locations of the memory...
		// The locations depends in some ocassions on the type of computer...
		/** Where the display file starting point is stored. */
		MCHEmul::Address D_FILEAddress () const
							{ return (systemVariable ("D_FILE")._address); }
		/** The location of the display file. */
		MCHEmul::Address D_FILE () const
							{ return (MCHEmul::Address (memory () -> values (D_FILEAddress (), 2), false)); }
		/** The location of the end of the display.
			In the ZX80 there is a specific variable with that. 
			In the ZX81 there isn't and it lasts until the vars space starts. */
		MCHEmul::Address DF_END () const
							{ return ((_type == Type::_ZX80) 
								? MCHEmul::Address (memory () -> values (systemVariable ("DF_END")._address, 2), false) 
								: VARS ()); }
		/** Where the variables of the system starting point is stored. */
		MCHEmul::Address VARSAddress () const
							{ return (systemVariable ("VARS")._address); }
		/** The location of the variables of the system */
		MCHEmul::Address VARS () const
							{ return (MCHEmul::Address (memory () -> values (VARSAddress (), 2), false)); }
		/** The location of the chars definition. */
		inline MCHEmul::Address CHARS () const;

		// To get snapshots of the memory...
		// They are used in some commands...
		/** Content of the display file. \n
			The location of the display file varies depending on the program 
			and also depending on the computer being emulated. \n
			Its initial position is located under the variable D_FILE. \n
			In the memory structure of the ZX81 like machines the VARS space follows the D_FILE,
			And where the VARS starts is located in the VARS variable.
			D_FILE and VARS variables location itself varies depending on the version of the computer emulated. 
			This computer-level helper reads a memory snapshot; it does not drive ULA rendering. */
		inline MCHEmul::UBytes displayFileSnapShot () const;
		/** To get the characters. */
		MCHEmul::Strings charsDrawSnapshot (MCHEmul::CPU* cpu, 
			const std::vector <size_t>& chrs = { }) const;

		/** To get a reference to the ULA chip. */
		const ULA* ula () const
							{ return (_ula); }
		ULA* ula ()
							{ return (_ula); }

		virtual bool initialize (bool iM = true) override;

		private:
		virtual void processEvent (const MCHEmul::Event& evnt, MCHEmul::Notifier* n) override;

		/** Samples the active-low INT input connected to address line A6. */
		virtual void specificComputerCycle () override;
		/** Removes an obsolete A6 request after a completed CPU transaction. */
		void removeA6InterruptRequest ();

		// Managing memory configuration...
		/** To get the configuration. */
		Memory::Configuration configuration () const
							{ return (static_cast <const ZX81::Memory*> (memory ()) -> configuration ()); }
		/** Adapt the ZX81 to the memory configuration. \n
			The parameter rs indicates whether to restart the computer. \n
			By default it is true. */
		void setConfiguration (Memory::Configuration cfg, Type t, bool rs = true);

		// Implementation
		static MCHEmul::Chips standardChips (VisualSystem vS, Type t);
		static MCHEmul::IODevices standardDevices (VisualSystem vS, Type t, void* nativeWindow);

		private:
		/** The video system used by ZX81 emulation. */
		VisualSystem _visualSystem;
		/** Which computer is being emulated indeed. */
		Type _type;

		// Implementation
		/** A reference to the ULA chip. */
		ULA* _ula;
		/** To control the status of the A6. */
		MCHEmul::Pulse _A6;
	};

	// ---
	inline MCHEmul::Address SinclairZX81::CHARS () const
	{
		return ((_type == Type::_ZX80)
			? MCHEmul::Address ({ 0x00, 0x0e }, false)
			: MCHEmul::Address (MCHEmul::Address ({ 0x00, 0x1e }, false)));
	}

	// ---
	inline MCHEmul::UBytes SinclairZX81::displayFileSnapShot () const
	{ 
		MCHEmul::Address dFI = D_FILE ();
		MCHEmul::Address dFE = DF_END ();

		// The ROM can leave these pointers unordered during boot or a reset.
		if (dFE.value () < dFI.value ())
			return (MCHEmul::UBytes ());

		return (memory () -> values (dFI, (size_t) (dFE.value () - dFI.value ())));
	}
}

#endif
  
// End of the file
/*@}*/
