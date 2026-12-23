/** \ingroup VIC20 */
/*@{*/

/**	
 *	@file	
 *	File: VIC20Emulator.hpp \n
 *	Framework: CPU Emulators library \n
 *	Author: Ignacio Cea Fornies (EMULATORS library) \n
 *	Creation Date: 09/12/2023 \n
 *	Description: The root class to define any VIC20 emulator.
 *	Versions: 1.0 Initial
 */

#ifndef __VIC20_VIC20EMULATOR__
#define __VIC20_VIC20EMULATOR__

#include <EMULATORS/incs.hpp>
#include <COMMODORE/incs.hpp>
#include <VIC20/VIC20.hpp>
#include <VIC20/IOPBuilder.hpp>

namespace VIC20
{
	/** The VIC20 emulator admits some additional parameters. */
	class VIC20Emulator : public COMMODORE::Emulator
	{
		public:
		/** The possible additional parameters of the VIC20 Emulator. */
		static const unsigned char _PARAMNTSC;
		static const unsigned char _PARAMBORDER;
		static const unsigned char _PARAMCONFIGURATION;

		/**
		  * Constructor:
		  * @param argv		: The parameters in the form of Strings.\n
		  *	The basic parameters for any VIC20 emulator are (apart of the ones defined by the parent: \n
		  *	/n				: To indicate if the visualization system is NTSC. PAL by default. \n
		  *	/b[COLOR]		: To draw a black box around the writable part of the screen. The color is optional. \n
		  * /w[CONF]		: To define the configuration of the machine when starting. 0 (unexpanded), 1 (3k), 2 (8k) ,3 (16k) ,4 or more (24k). \n
		  * @param cS		: A reference to the communication system. It can be nullptr if no required.
		  */
		VIC20Emulator (const MCHEmul::CommandLineArguments& args,
			MCHEmul::CommunicationSystem* cS = nullptr, void* nativeWindow = nullptr)
			: COMMODORE::Emulator (args, cS), _nativeWindow (nativeWindow)
							{ }

		virtual void printOutParameters (std::ostream& o = std::cout) const override;

		/** To know whether the visualizacion system is or not NTSC. */
		bool NTSCSystem () const
							{ return (cmdlineArguments ().existsArgument (_PARAMNTSC)); }

		/** To know whether the border has or not to be drawn. */
		bool drawBorder () const
							{ return (cmdlineArguments ().existsArgument (_PARAMBORDER)); }
		unsigned int borderColor () const // Black by default!...
							{ return (drawBorder () ? cmdlineArguments ().argumentAsInt (_PARAMBORDER) : 0); }
	
		/** To know the parameter related with the type of computer configuration. */
		bool configuration () const
							{ return (cmdlineArguments ().existsArgument (_PARAMCONFIGURATION)); }
		inline unsigned int configurationMode () const; // Not expanded by default!

		/** To add the peripherals linked to the computer, according to the parameters. */
		virtual bool initialize () override;

		protected:
		/** The visualization system is sometimes linked to the language. \n
			So several test must be done before created the computer or to create a standard one instead. */
		virtual MCHEmul::Computer* createComputer () const override;
		virtual MCHEmul::IOPeripheralBuilder* createPeripheralBuilder () const override
							{ return (new IOPeripheralBuilder); }
		virtual MCHEmul::FileIO* createFileReader () const override
							{ return (new MCHEmul::FileIO 
								(MCHEmul::FileTypeIOList (
									{ new COMMODORE::CRTFileTypeIO /** Cartridges. */,
									  new COMMODORE::TAPFileTypeIO /** Tapes. */,
									  new COMMODORE::PRGFileTypeIO /** Very simple PRG files. */,
									  new COMMODORE::D64FileTypeIO /** Disk images. */,
									  new COMMODORE::KeystrokeTypeIO /** Keystroke data. */,
									  new MCHEmul::RawFileTypeIO /** Row data. */ }))); }

		private:
		void* _nativeWindow; // Borrowed from the host, which outlives the emulator.
	};

	// ---
	inline unsigned int VIC20::VIC20Emulator::configurationMode () const
	{ 
		unsigned int result = 
			configuration () 
				? cmdlineArguments ().argumentAsInt (_PARAMCONFIGURATION) 
				: 0; /** Not expanded. */
		return ((result > 9) ? 9 : result); 
	}
}

#endif
  
// End of the file
/*@}*/
