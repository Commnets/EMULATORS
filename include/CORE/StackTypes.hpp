/** \ingroup CORE */
/*@{*/

/**	
 *	@file	
 *	File: StackTypes.hpp \n
 *	Framework: CPU Emulators library \n
 *	Author: Ignacio Cea Fornies (EMULATORS library) \n
 *	Creation Date: 11/04/2021 \n
 *	Description: Defines different possibilities to implement the stack behaviour.
 *	Versions: 1.0 Initial
 */

#ifndef __MCHEMUL_STACKTYPES__
#define __MCHEMUL_STACKTYPES__

#include <CORE/Stack.hpp>
#include <CORE/Memory.hpp>

namespace MCHEmul
{
	/** A subset of the physical storage that behaves like a stack. 
		In some CPU, like 6500 family, the stack is just a specific zone of the memory (page 0 in this case), 
		so an implementation in this way could be the right way to model it. */
	class PhysicalStorageStackSubset : 
		public PhysicalStorageSubset, public Stack
	{
		public:
		PhysicalStorageStackSubset 
			(int id, PhysicalStorage* ps, size_t pp, const Address& iA, size_t s, 
			 const Behaviour& cfg = Behaviour ())
			: PhysicalStorageSubset (id, ps, pp, iA, s),
			  Stack (initialAddress (), size (), cfg)
							{ setClassName ("Stack"); }

		/** Adding the information from the memory and from the stack behaviour. */
		virtual void initialize () override;

		/**
		  *	The name of the fields are: \n
		  * MEMORY		= InfoStructure: Information about the memory itself. \n
		  * The same sttributes than the StackBehaviour class, as this class is a subset of the StackBehaviour. \n
		  */
		virtual InfoStructure getInfoStructure () const override;

		protected:
		// Stack methods...
		/** In this case the keep and the recover methods are equivalent to set and value. */
		virtual void keep (const Address& a, const UByte& dt) override
							{ set (a, dt); }
		virtual const UByte& recover (const Address& a) const override
							{ return (value (a)); }
	};

	/** When the whole memory behaves also like an stack. \n
		In some processors like Z80, the whoole memory is also the stack,
		so an implementation in this way could be the best way to model it. */
	class MemoryStack : public Memory, public Stack
	{
		public:
		/** The behaviour of the stack is received as parameter although
			a default one is provided by default. */
		MemoryStack
			(int id, const Content& cnt, const Attributes& attrs = { }, 
				const Behaviour& cfg = Behaviour (), size_t tz = 10)
			: Memory (id, cnt, attrs, tz),
			  // Notice that the initial address es always 0, but represented with the size of the whole memory!
			  Stack (Address (MCHEmul::bytesToRepresent (size () - 1), 0), size (), cfg)
							{ setClassName ("Stack"); } // It is no longer just a "Memory"

		/** Initializes the memory and resets the stack. */
		virtual bool initialize () override;

		/** Includes the memory and stack attributes. \n
		  * PhysicalStorageSubset256 contains up to 256 bytes around the stack pointer. */
		virtual InfoStructure getInfoStructure () const override;

		protected:
		/* *In this case the stack will be always the memory itself. */
		virtual Stack* lookForStack () override final // Cannot be overloaded any more, as the stack is the memory itself.
							{ return (this); }

		// Stack methods...
		/** In this case the keep and the recover methods are equivalent to set and value. */
		virtual void keep (const Address& a, const UByte& dt) override
							{ set (a, dt); }
		virtual const UByte& recover (const Address& a) const override
							{ return (value (a)); }
	};
}

#endif
  
// End of the file
/*@}*/
