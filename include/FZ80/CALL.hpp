/** \ingroup FZ80 */
/*@{*/

/**	
 *	@file	
 *	File: CALL.hpp \n
 *	Framework: CPU Emulators library \n
 *	Author: Ignacio Cea Fornies (EMULATORS library) \n
 *	Creation Date: 29/10/2023 \n
 *	Description: The list of generic CALL related instructions used by any FZX80 family. \n
 *				 The no documented instructions have also been included.
 *	Versions: 1.0 Initial
 */

#ifndef __FZX80_CALLINSTRUCTIONS__
#define __FZX80_CALLINSTRUCTIONS__

#include <FZ80/Instruction.hpp>

namespace FZ80
{
	/** To call a subrotine. */
	class CALL_General : public Instruction
	{
		public:
		CALL_General (unsigned int c, unsigned int mp, unsigned int cc,
				const MCHEmul::InstructionDefined::CycleStructure& cS, 
				const std::string& t)
			: Instruction (c, mp, cc, cS, t)
							{ }
		CALL_General (unsigned int c, unsigned int mp, unsigned int cc,
			const std::string& t, const FZ80::MCyclesStructure& mCS,
			unsigned int opcodeFetchWaitStates = 0)
			: Instruction (c, mp, cc, t, mCS, opcodeFetchWaitStates)
							{ }
		CALL_General (unsigned int c, unsigned int mp, unsigned int cc,
			const std::string& t, const FZ80::MCyclesStructures& mCSs,
			unsigned int opcodeFetchWaitStates = 0)
			: Instruction (c, mp, cc, t, mCSs, opcodeFetchWaitStates)
							{ }

		protected:
		inline bool executeBranch (bool a); // Using the parameter 1 and 2 always!
	};

	// ---
	inline bool CALL_General::executeBranch (bool a)
	{
		if (a)
			_additionalCycles = 7; // Always 7 cycles more when the condition is found!

		MCHEmul::ProgramCounter& pc = cpu () -> programCounter ();
		stack () -> push (pc.asAddress ().values ());
		pc.setAddress (MCHEmul::Address ({ parameters ()[2].value (), parameters ()[1].value () }, true)); 
		// Little endian, but the interchage of the bytes has already been done in the code, 
		// That's why the value true, instead false! (it is quicker)...

		return (!stack () -> overflow ());
	}

	// Absolute...
	_INSTZ80_MC_FROM (0xCD,	3, 17,		"CALL [%2]",			CALL, CALL_General,
		_Z80_M1 (), _Z80_MR3 (), _Z80_MR4 (), _Z80_MW3 (), _Z80_MW3 ());

	// CALL Depending on the value of the flags...
	// Alternative 0 is not taken; alternative 1 includes the two stack writes.
	_INSTZ80_MCS_FROM (0xC4,	3, 10,	"CALL NZ,[%2]",			CALL_NZ, CALL_General,							// 7 cycles more when the condition is true
		FZ80::MCyclesStructure { _Z80_M1 (), _Z80_MR3 (), _Z80_MR3 () },
		FZ80::MCyclesStructure { _Z80_M1 (), _Z80_MR3 (), _Z80_MR4 (), _Z80_MW3 (), _Z80_MW3 () });

	_INSTZ80_MCS_FROM (0xCC,	3, 10,	"CALL Z,[%2]",			CALL_Z, CALL_General,							// 7 cycles more when the condition is true
		FZ80::MCyclesStructure { _Z80_M1 (), _Z80_MR3 (), _Z80_MR3 () },
		FZ80::MCyclesStructure { _Z80_M1 (), _Z80_MR3 (), _Z80_MR4 (), _Z80_MW3 (), _Z80_MW3 () });

	_INSTZ80_MCS_FROM (0xD4,	3, 10,	"CALL NC,[%2]",			CALL_NC, CALL_General,							// 7 cycles more when the condition is true
		FZ80::MCyclesStructure { _Z80_M1 (), _Z80_MR3 (), _Z80_MR3 () },
		FZ80::MCyclesStructure { _Z80_M1 (), _Z80_MR3 (), _Z80_MR4 (), _Z80_MW3 (), _Z80_MW3 () });

	_INSTZ80_MCS_FROM (0xDC,	3, 10,	"CALL C,[%2]",			CALL_C, CALL_General,							// 7 cycles more when the condition is true
		FZ80::MCyclesStructure { _Z80_M1 (), _Z80_MR3 (), _Z80_MR3 () },
		FZ80::MCyclesStructure { _Z80_M1 (), _Z80_MR3 (), _Z80_MR4 (), _Z80_MW3 (), _Z80_MW3 () });

	_INSTZ80_MCS_FROM (0xE4,	3, 10,	"CALL PO,[%2]",			CALL_PO, CALL_General,							// 7 cycles more when the condition is true
		FZ80::MCyclesStructure { _Z80_M1 (), _Z80_MR3 (), _Z80_MR3 () },
		FZ80::MCyclesStructure { _Z80_M1 (), _Z80_MR3 (), _Z80_MR4 (), _Z80_MW3 (), _Z80_MW3 () });

	_INSTZ80_MCS_FROM (0xEC,	3, 10,	"CALL PE,[%2]",			CALL_PE, CALL_General,							// 7 cycles more when the condition is true
		FZ80::MCyclesStructure { _Z80_M1 (), _Z80_MR3 (), _Z80_MR3 () },
		FZ80::MCyclesStructure { _Z80_M1 (), _Z80_MR3 (), _Z80_MR4 (), _Z80_MW3 (), _Z80_MW3 () });

	_INSTZ80_MCS_FROM (0xF4,	3, 10,	"CALL P,[%2]",			CALL_P, CALL_General,							// 7 cycles more when the condition is true
		FZ80::MCyclesStructure { _Z80_M1 (), _Z80_MR3 (), _Z80_MR3 () },
		FZ80::MCyclesStructure { _Z80_M1 (), _Z80_MR3 (), _Z80_MR4 (), _Z80_MW3 (), _Z80_MW3 () });

	_INSTZ80_MCS_FROM (0xFC,	3, 10,	"CALL M,[%2]",			CALL_M, CALL_General,							// 7 cycles more when the condition is true
		FZ80::MCyclesStructure { _Z80_M1 (), _Z80_MR3 (), _Z80_MR3 () },
		FZ80::MCyclesStructure { _Z80_M1 (), _Z80_MR3 (), _Z80_MR4 (), _Z80_MW3 (), _Z80_MW3 () });

	/** Like call but to specific locations onpage 0. */
	class RST_General : public Instruction
	{
		public:
		RST_General (unsigned int c, unsigned int mp, unsigned int cc,
				const MCHEmul::InstructionDefined::CycleStructure& cS, 
				const std::string& t)
			: Instruction (c, mp, cc, cS, t)
							{ }
		RST_General (unsigned int c, unsigned int mp, unsigned int cc,
			const std::string& t, const FZ80::MCyclesStructure& mCS,
			unsigned int opcodeFetchWaitStates = 0)
			: Instruction (c, mp, cc, t, mCS, opcodeFetchWaitStates)
							{ }
		RST_General (unsigned int c, unsigned int mp, unsigned int cc,
			const std::string& t, const FZ80::MCyclesStructures& mCSs,
			unsigned int opcodeFetchWaitStates = 0)
			: Instruction (c, mp, cc, t, mCSs, opcodeFetchWaitStates)
							{ }

		protected:
		// Using the parameter t as an index to the address...
		inline bool executeBranch (char t);
	};

	// ---
	inline bool RST_General::executeBranch (char t)
	{
		static const std::vector <MCHEmul::Address> _DIRS =
			{
				MCHEmul::Address ({ 0x00, 0x00 }, false), // All little endian!
				MCHEmul::Address ({ 0x08, 0x00 }, false),
				MCHEmul::Address ({ 0x10, 0x00 }, false),
				MCHEmul::Address ({ 0x18, 0x00 }, false),
				MCHEmul::Address ({ 0x20, 0x00 }, false),
				MCHEmul::Address ({ 0x28, 0x00 }, false),
				MCHEmul::Address ({ 0x30, 0x00 }, false),
				MCHEmul::Address ({ 0x38, 0x00 }, false)
			};

		MCHEmul::ProgramCounter& pc = cpu () -> programCounter ();
		stack () -> push (pc.asAddress ().values ());
		pc.setAddress (_DIRS [(size_t) t]);

		return (!stack () -> overflow ());
	}

	// Absolute...
	_INSTZ80_MC_FROM (0xC7,	1, 11,		"RST 00h",				RST_00, RST_General,
		_Z80_M1_5 (), _Z80_MW3 (), _Z80_MW3 ());

	_INSTZ80_MC_FROM (0xCF,	1, 11,		"RST 08h",				RST_08, RST_General,
		_Z80_M1_5 (), _Z80_MW3 (), _Z80_MW3 ());

	_INSTZ80_MC_FROM (0xD7,	1, 11,		"RST 10h",				RST_10, RST_General,
		_Z80_M1_5 (), _Z80_MW3 (), _Z80_MW3 ());

	_INSTZ80_MC_FROM (0xDF,	1, 11,		"RST 18h",				RST_18, RST_General,
		_Z80_M1_5 (), _Z80_MW3 (), _Z80_MW3 ());

	_INSTZ80_MC_FROM (0xE7,	1, 11,		"RST 20h",				RST_20, RST_General,
		_Z80_M1_5 (), _Z80_MW3 (), _Z80_MW3 ());

	_INSTZ80_MC_FROM (0xEF,	1, 11,		"RST 28h",				RST_28, RST_General,
		_Z80_M1_5 (), _Z80_MW3 (), _Z80_MW3 ());

	_INSTZ80_MC_FROM (0xF7,	1, 11,		"RST 30h",				RST_30, RST_General,
		_Z80_M1_5 (), _Z80_MW3 (), _Z80_MW3 ());

	_INSTZ80_MC_FROM (0xFF,	1, 11,		"RST 38h",				RST_38, RST_General,
		_Z80_M1_5 (), _Z80_MW3 (), _Z80_MW3 ());

	// RET
	class RET_General : public Instruction
	{
		public:
		RET_General (unsigned int c, unsigned int mp, unsigned int cc, 
				const MCHEmul::InstructionDefined::CycleStructure& cS, 
				const std::string& t)
			: Instruction (c, mp, cc, cS, t)
							{ }
		RET_General (unsigned int c, unsigned int mp, unsigned int cc,
			const std::string& t, const FZ80::MCyclesStructure& mCS,
			unsigned int opcodeFetchWaitStates = 0)
			: Instruction (c, mp, cc, t, mCS, opcodeFetchWaitStates)
							{ }
		RET_General (unsigned int c, unsigned int mp, unsigned int cc,
			const std::string& t, const FZ80::MCyclesStructures& mCSs,
			unsigned int opcodeFetchWaitStates = 0)
			: Instruction (c, mp, cc, t, mCSs, opcodeFetchWaitStates)
							{ }

		protected:
		// a = true when additional cycles mut taken into account. true by default!
		inline bool executeReturn (bool a = true); // Using the parameter 1 always!
	};

	// ---
	inline bool RET_General::executeReturn (bool a)
	{
		if (a) 
			_additionalCycles = 6; 

		cpu () -> programCounter ().setAddress (MCHEmul::Address (stack () -> pull (2), false)); // Little endian!

		return (!stack () -> overflow ());
	}

	// Absolute
	_INSTZ80_MC_FROM (0xC9,	1, 10,		"RET",					RET, RET_General,
		_Z80_M1 (), _Z80_MR3 (), _Z80_MR3 ());

	// RET Depending on the value of the flags...
	// Alternative 0 is not taken; alternative 1 includes the two stack reads.
	_INSTZ80_MCS_FROM (0xC0,	1, 5,	"RET NZ",				RET_NZ, RET_General,							// 6 cycles more when the condition is true
		FZ80::MCyclesStructure { _Z80_M1_5 () },
		FZ80::MCyclesStructure { _Z80_M1_5 (), _Z80_MR3 (), _Z80_MR3 () });

	_INSTZ80_MCS_FROM (0xC8,	1, 5,	"RET Z",				RET_Z, RET_General,								// 6 cycles more when the condition is true
		FZ80::MCyclesStructure { _Z80_M1_5 () },
		FZ80::MCyclesStructure { _Z80_M1_5 (), _Z80_MR3 (), _Z80_MR3 () });

	_INSTZ80_MCS_FROM (0xD0,	1, 5,	"RET NC",				RET_NC, RET_General,							// 6 cycles more when the condition is true
		FZ80::MCyclesStructure { _Z80_M1_5 () },
		FZ80::MCyclesStructure { _Z80_M1_5 (), _Z80_MR3 (), _Z80_MR3 () });

	_INSTZ80_MCS_FROM (0xD8,	1, 5,	"RET C",				RET_C, RET_General,								// 6 cycles more when the condition is true
		FZ80::MCyclesStructure { _Z80_M1_5 () },
		FZ80::MCyclesStructure { _Z80_M1_5 (), _Z80_MR3 (), _Z80_MR3 () });

	_INSTZ80_MCS_FROM (0xE0,	1, 5,	"RET PO",				RET_PO, RET_General,							// 6 cycles more when the condition is true
		FZ80::MCyclesStructure { _Z80_M1_5 () },
		FZ80::MCyclesStructure { _Z80_M1_5 (), _Z80_MR3 (), _Z80_MR3 () });

	_INSTZ80_MCS_FROM (0xE8,	1, 5,	"RET PE",				RET_PE, RET_General,							// 6 cycles more when the condition is true
		FZ80::MCyclesStructure { _Z80_M1_5 () },
		FZ80::MCyclesStructure { _Z80_M1_5 (), _Z80_MR3 (), _Z80_MR3 () });

	_INSTZ80_MCS_FROM (0xF0,	1, 5,	"RET P",				RET_P, RET_General,								// 6 cycles more when the condition is true
		FZ80::MCyclesStructure { _Z80_M1_5 () },
		FZ80::MCyclesStructure { _Z80_M1_5 (), _Z80_MR3 (), _Z80_MR3 () });

	_INSTZ80_MCS_FROM (0xF8,	1, 5,	"RET M",				RET_M, RET_General,								// 6 cycles more when the condition is true
		FZ80::MCyclesStructure { _Z80_M1_5 () },
		FZ80::MCyclesStructure { _Z80_M1_5 (), _Z80_MR3 (), _Z80_MR3 () });

	// From interrupt!
	// Maskarable...
	_INSTZ80_MC_FROM (0xED4D,	2, 14,	"RETI",					RET_I, RET_General,
		_Z80_M1 (), _Z80_M1 (), _Z80_MR3 (), _Z80_MR3 ());

	// Non maskarable!
	_INSTZ80_MC_FROM (0xED45,	2, 14,	"RETN",					RET_N, RET_General,
		_Z80_M1 (), _Z80_M1 (), _Z80_MR3 (), _Z80_MR3 ());

}

#endif
  
// End of the file
/*@}*/
