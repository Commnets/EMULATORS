/** \ingroup ZX81 */
/*@{*/

/**	
 *	@file	
 *	File: ZX81Emulator.hpp \n
 *	Framework: CPU Emulators library \n
 *	Author: Ignacio Cea Fornies (EMULATORS library) \n
 *	Creation Date: 25/03/2024 \n
 *	Description: The root class to define any ZX81 emulator.
 *	Versions: 1.0 Initial
 */

#ifndef __ZX81_ZX81EMULATOR__
#define __ZX81_ZX81EMULATOR__

#include <EMULATORS/Emulator.hpp>
#include <SINCLAIR/incs.hpp>
#include <ZX81/ASCIIToCodeConverter.hpp>
#include <ZX81/ZX81.hpp>
#include <ZX81/FileIO.hpp>
#include <ZX81/IOPBuilder.hpp>

namespace ZX81
{
	/** The ZX81 emulator admits some additional parameters. */
	class ZX81Emulator : public MCHEmul::Emulator
	{
		public:
		/** The possible additional parameters of the ZX81 Emulator. */
		static const unsigned char _PARAMNTSC;
		static const unsigned char _PARAMBORDER;
		static const unsigned char _PARAMCONFIGURATION;
		static const unsigned char _PARAMMACHINE;

		/**
		  * Constructor:
		  * @param argv		: The parameters in the form of Strings.\n
		  *	The basic parameters for any ZX81 emulator are (apart of the ones defined by the parent: \n
		  *	/n				: To indicate if the visualization system is NTSC. PAL by default. \n
		  *	/b[COLOR]		: To draw a black box around the writable part of the screen. The color is optional. \n
		  * /w[CONF]		: Memory configuration: 0 (unexpanded), 1 (16K expansion), 2 (16K expansion with WRX refresh-read capability). \n
		  *					Ignored for ZX80. \n
		  * /m[MACHINE]		: To define the type of ROM loaded: 0 (ZX80), 1 (ZX81_1 old), 2 (ZX81_2 rare), 3 (ZX81_3 newest).
		  * @param cS		: A reference to the communication system. It can be nullptr if no required. \n
		  * @param nativeWindow: Optional window borrowed from the host, which outlives the emulator.
		  */
		ZX81Emulator (const MCHEmul::CommandLineArguments& args,
			MCHEmul::CommunicationSystem* cS = nullptr, void* nativeWindow = nullptr)
			: MCHEmul::Emulator (args, cS),
			  _nativeWindow (nativeWindow) { }

		virtual void printOutParameters (std::ostream& o = std::cout) const override;

		/** To know whether the visualizacion system is or not NTSC. */
		bool NTSCSystem () const
							{ return (cmdlineArguments ().existsArgument (_PARAMNTSC)); }

		/** To know whether the border has or not to be drawn. */
		bool drawBorder () const
							{ return (cmdlineArguments ().existsArgument (_PARAMBORDER)); }
		/** The grid colour ranges from 0 to 15. \n
			The default is black (0). Values above 15 select 15. */
		inline unsigned int borderColor () const;
	
		/** To know the parameter related with the type of computer configuration. */
		bool configuration () const
							{ return (cmdlineArguments ().existsArgument (_PARAMCONFIGURATION)); }
		inline unsigned int configurationMode () const; // Not expanded by default!

		/** To know which is the type of computer to be emulated: 
			Type::_ZX80 = 0, Type::_ZX811 = 1, Type::_ZX812 = 2, Type::_ZX813 = 3. */
		Type emulatedComputer () const;

		/** To add the peripherals linked to the computer, according to the parameters. */
		virtual bool initialize () override;

		protected:
		virtual ASCIIToCodeConverter* createASCIIToCodeConverter () const override
							{ return (new ASCIIToCodeConverter); } // The ZX81 version...
		virtual MCHEmul::Computer* createComputer () const override;
		virtual MCHEmul::IOPeripheralBuilder* createPeripheralBuilder () const override
							{ return (new IOPeripheralBuilder); }
		virtual MCHEmul::FileIO* createFileReader () const override
							{ return (new MCHEmul::FileIO 
								(MCHEmul::FileTypeIOList (
									{	new OAndPFileTypeIO, /** O, 80, P, 81 and P81 extensions. */
										new SINCLAIR::TZXFileTypeIO,
										new KeystrokeTypeIO (emulatedComputer ()),
										new MCHEmul::RawFileTypeIO /** Row data. */ }))); }

		private:
		void* _nativeWindow;
	};

	// ---
	inline unsigned int ZX81Emulator::borderColor () const
	{ 
		int bC = drawBorder () 
			? cmdlineArguments ().argumentAsInt (_PARAMBORDER) : 0;

		return (bC > 15 ? 15 : bC); 
	}

	// ---
	inline unsigned int ZX81Emulator::configurationMode () const
	{ 
		return (
			configuration () 
				? cmdlineArguments ().argumentAsInt (_PARAMCONFIGURATION) 
				: 0 /** The meaning of the default value will depend onthe computer emulatted, usually NOT EXPANDED. */);
	}
}

#endif
  
// End of the file
/*@}*/
