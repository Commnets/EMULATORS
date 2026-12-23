/** \ingroup VIC20 */
/*@{*/

/**	
 *	@file	
 *	File: Screen.hpp \n
 *	Framework: CPU Emulators library \n
 *	Author: Ignacio Cea Fornies (EMULATORS library) \n
 *	Creation Date: 09/12/2023 \n
 *	Description: The screen linked to the VIC20.
 *	Versions: 1.0 Initial
 */

#ifndef __VIC20_SCREEN__
#define __VIC20_SCREEN__

#include <CORE/incs.hpp>
#include <COMMODORE/incs.hpp>

namespace VIC20
{
	/** The VIC20 screen is one of the very basic IO systems. */
	class Screen : public MCHEmul::Screen
	{
		public:
		static const int _ID = 200;
		
		Screen (double hz, int w, int h, const MCHEmul::Attributes& attrs, void* nativeWindow = nullptr);

		protected:
		virtual void drawAdditional () override;

		// The char code and the ASCII code ar quite similar!
		virtual size_t charCodeFromASCII (unsigned char id) const override
							{ return ((size_t) (id & ~0b01000000)); }
	};

	/** Screen valid for NTSC systems. Used in USA. */
	class ScreenNTSC final : public Screen
	{
		public:
		explicit ScreenNTSC (void* nativeWindow = nullptr);
	};

	/** Screen valid for PAL systems. Used in Europe. */
	class ScreenPAL final : public Screen
	{
		public:
		explicit ScreenPAL (void* nativeWindow = nullptr);
	};
}

#endif
  
// End of the file
/*@}*/
