/** \ingroup FZ80 */
/*@{*/

/**	
 *	@file	
 *	File: TestElements.hpp \n
 *	Framework: CPU Emulators library \n
 *	Author: Ignacio Cea Fornies (EMULATORS library) \n
 *	Creation Date: 02/06/2024 \n
 *	Description: Basic elements (including a CPU) to test.
 *	Versions: 1.0 Initial
 */

#ifndef __FZ80_TESTELMNTS__
#define __FZ80_TESTELMNTS__

#include <FZ80/CZ80.hpp>
#include <ostream>

namespace FZ80
{
	/** A port to test. \n
		The value returned is always the high byte if the address bus received. \n
		When set it does not do anything. */
	class PortTest : public FZ80::Z80Port
	{
		public:
		PortTest ()
			: FZ80::Z80Port (0, "test")
							{ }

		virtual MCHEmul::UByte value (unsigned short ab, unsigned char id) const override
								{ return (MCHEmul::UByte ((unsigned char) ((ab & 0xff00) >> 8))); }
		virtual void setValue (unsigned short ab, unsigned char id, const MCHEmul::UByte& v) override
								{ /** does nothing. */ }
	};

	/** A single 64K RAM subset for functional testing. */
	class PlainMemoryTest final : public MCHEmul::MemoryStack
	{
		public:
		PlainMemoryTest ()
			: MCHEmul::MemoryStack (0, basicContent (), { },
				MCHEmul::Stack::Behaviour (true, false /** Pointing to the last written. */,
					false /** No overflow detection. */, -1))
								{ }

		virtual bool initialize () override;

		private:
		virtual MCHEmul::MemoryView* lookForCPUView () override
							{ return (view (0)); }

		static MCHEmul::Memory::Content basicContent ();
	};

	/** 64K RAM for performance testing. The first 4K consist of sixteen 256-byte subsets. */
	class FragmentatedMemoryTest final : public MCHEmul::MemoryStack
	{
		public:
		FragmentatedMemoryTest ()
			: MCHEmul::MemoryStack (0, basicContent (), { },
				MCHEmul::Stack::Behaviour (true, false /** Pointing to the last written. */,
					false /** No overflow detection. */, -1))
								{ }

		virtual bool initialize () override;

		private:
		virtual MCHEmul::MemoryView* lookForCPUView () override
							{ return (view (0)); }

		static MCHEmul::Memory::Content basicContent ();
	};

	/** A CPU with the previous basic elements. \n
		The Test owns also the memory and destroy it when deleted. */
	class TestZ80 final : public CZ80
	{
		public:
		TestZ80 (MCHEmul::Memory* m);

		~TestZ80 ()
			{ delete (_memory); }

		/** Functional checks for the Z80 maskable interrupt modes. */
		bool testInterrupts (std::ostream& o);

		private:
		bool prepareInterruptTest
			(unsigned char mode, unsigned short pc, unsigned short sp, unsigned char i);
		bool reportInterruptTest
			(bool ok, const std::string& name, std::ostream& o) const;

		protected:
		// Implementation
		MCHEmul::Memory* _memory;
	};
}

#endif
  
// End of the file
/*@}*/
