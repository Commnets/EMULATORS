/** \ingroup TEXASINSTRUMENTS */
/*@{*/

/**	
 *	@file	
 *	File: TMS99xxFamilyRegisters.hpp \n
 *	Framework: CPU Emulators library \n
 *	Author: Ignacio Cea Fornies (EMULATORS library) \n
 *	Creation Date: 28/03/2024 \n
 *	Description: The registers of the TMS99xxFamily.
 *	Versions: 1.0 Initial
 *  Based on the standard (toshiba): https://www.cs.columbia.edu/~sedwards/papers/TMS9918.pdf
 */

#ifndef __TEXASINSTRUMENTS_TMS99XXFAMILYREGISTERS__
#define __TEXASINSTRUMENTS_TMS99XXFAMILYREGISTERS__

#include <CORE/incs.hpp>

namespace TEXASINSTRUMENTS
{
	/** The registers of the TMS99xxFamily chip. \n
		The registers include the video memory. \n
		That memory is not accesed ever from outside but only through the registers. \n
		The chip includes a register (16bits) that point out to a physical position in that memory. \n
		That position is automatically incremented when reading or writting values to the video RAM. */
	class TMS99xxFamilyRegisters : public MCHEmul::ChipRegisters
	{
		friend class TMS99xxFamily;

		public:
		/** To identify the attributes of a sprite. */
		struct SpriteDefinition
		{
			SpriteDefinition (unsigned char id)
				: _id (id),
				  _posX (0), _posY (0), 
				  _pattern (0), 
				  _color (0),
				  _16pixels (false), _enlarged (false),
				  _earlyClock (false),
				  _data ({ })
							{ }

			/** Return true if the sprite is visible at raster line rL. \n
				The raster line 0 happens at the beginning of the visible zone. \n
				Takes into account whether the sprite is expanded and it is 16 pixels wide or only 8. \n
				Returns also the line visible within the definition. If it is not visible that value makes no sense. \n
				The method receives also the size of the upper border (that will depend on the projection system). */
			inline bool visibleAtVisibleLine 
				(unsigned short vL, unsigned short uB, size_t& dF) const;
			/** Return true if the sprite is visible in the position x. \n
				The position y has the same reference than the position of the sprite. \n
				It take sinto account whether the early clock is set up or not. \n
				Returns also which is "bit" visible. It is not visible that value makes no sense. \n
				The methos receives also the size of the left border (that will depend on the projection system). */
			inline bool visibleAtVisiblePosition 
				(unsigned short vP, unsigned short lB, size_t& dP) const;

			/** To get the info of the sprite as a set of strings. */
			MCHEmul::Strings spriteDrawSnapShot () const;

			/**
			  *	The name of the fields are: \n
			  * ID			= Attribute: Sprite number from 1 to 32. \n
			  * POSX		= Attribute: Horizontal sprite position. \n
			  * POSY		= Attribute: Vertical sprite position as stored in VRAM. \n
			  * PATTERN		= Attribute: Sprite pattern number. \n
			  * COLOR		= Attribute: Sprite palette color. \n
			  * 16PIXELS	= Attribute: Whether the sprite uses a 16 by 16 pattern. \n
			  * ENLARGED	= Attribute: Whether the sprite is magnified. \n
			  * EARLYCLOCK	= Attribute: Whether the sprite is shifted 32 pixels to the left. \n
			  * BYTES		= Attribute: Bytes defining the sprite pattern.
			  */
			MCHEmul::InfoStructure getInfoStructure () const;

			unsigned char _id; // The id of the sprite defition (from 0 to 31).
			unsigned char _posX, _posY; // The position in the memory...
			unsigned char _pattern; // Block of info where to find the definition of the sprite
			unsigned int _color; // From the palette...
			bool _16pixels; // Whether it is 16 pixels wide definition or not...
			bool _enlarged; // Whether it is expanded of not...
			bool _earlyClock; // To show the sprite 32 pixels in advance inthe X axis...
			std::vector <MCHEmul::UByte> _data;
		};

		static const unsigned int _ID = 1200;

		/** The different graphic modes. */
		static const unsigned char _GRAPHICIMODE	= 0;
		static const unsigned char _TEXTMODE		= 1;
		static const unsigned char _MULTICOLORMODE	= 2;
		static const unsigned char _GRAPHICIIMODE	= 4;
		// The rest (up to 8) can be used but they have a non offical behaviour...
		// They are combinations of the prvious modes at the end of the day..
		static const unsigned char _UNDOCUMENTED12	= 3; // A text mode with access to three block of patterns (like _MULTOCLORMODE)
		static const unsigned char _UNDOCUMENTED23	= 6; // A graphic mode with access to three block of patterns (like _GRAPHICIIMODE)
		static const unsigned char _UNDOCUMENTED13	= 5; // These tow modes seem to be "wired".
		static const unsigned char _UNDOCUMENTED123	= 7; // They draw in a screen of 40x24 chars a fixed pattern of color.

		// Constructors...
		/** This constructor is used when the registers will be used directly from the Chip
			and this one from the port manager. \n
			That is when the chip is working under a processor which devices are managed by ports. \n
			A temporal internal phisical memory is created and it is deleted when detroyed. \n
			@see attribute _internalPhysicalMemory */
		TMS99xxFamilyRegisters (size_t vS = 0x4000); // 16k of RAM...the minimum
		/** This constructor is used when the registers are used as an extension of the memory
			and they are accessed from outside. \n
			The physical memory is not owned by this class but the computer (memory class). */
		TMS99xxFamilyRegisters (MCHEmul::PhysicalStorage* ps, size_t pp, const MCHEmul::Address& a, size_t s, size_t vS = 0x4000); 

		/** This chip has only 2 registers valid: 0 & 1 */
		virtual size_t numberRegisters () const override
							{ return (2); }

		// Accesing to the important registers...
		/** Whether the system is or not active. */
		bool blankScreen () const
							{ return (_blankScreen); }
		/** The text color. */
		unsigned char textColor () const
							{ return (_textColor); }
		/** The background color. */
		unsigned char backDropColor () const
							{ return (_backdropColor); }

		// Manage the internal video memory of the chip...
		// Take care because no boundaries checks are done!
		size_t videoMemorySize () const
							{ return (_videoMemory.size ()); }
		const std::vector <MCHEmul::UByte>& videoMemory () const
							{ return (_videoMemory); }
		const MCHEmul::UByte& videoData (const MCHEmul::Address& pos) const
							{ return (_videoMemory [(size_t) pos.value ()]); }
		std::vector <MCHEmul::UByte> videoData (const MCHEmul::Address& pos, size_t nB) const
							{ return (std::vector <MCHEmul::UByte> 
								(_videoMemory.begin () + pos.value (), 
								 _videoMemory.begin () + pos.value () + nB /** The last is no included. */)); }
		void setVideoData (const MCHEmul::Address& pos, const MCHEmul::UByte& v)
							{ _videoMemory [(size_t) pos.value ()] = v; }

		/** Advances the pending CPU transfer by one internal VDP cycle. */
		inline void clockVRAMAccess ();

		virtual void initialize () override;

		/**
		  *	The name of the fields are: \n
		  * The attributes and infostructures of the parent class, plus: \n
		  * MEMSIZE				= Attribute: Size of the video RAM in bytes. \n
		  * GRAPHICMODE			= Attribute: Active graphic mode. \n
		  * EXTERNALVIDEO		= Attribute: Whether external video input is enabled. \n
		  * 16KVIDEO			= Attribute: Whether the 16 KB video configuration is selected. \n
		  * BLANKSCREEN			= Attribute: Whether the screen is blanked. \n
		  * SPRITES16PIXELS		= Attribute: Whether sprites use 16 by 16 patterns. \n
		  * SPRITESENLARGED		= Attribute: Whether sprites are magnified. \n
		  * LAUNCHINTERRUPT		= Attribute: Whether the vertical interrupt is enabled. \n
		  * NAMEADDRESS			= Attribute: Pattern name table base address. \n
		  * COLORADDRESS		= Attribute: Color table base address. \n
		  * PATTERNADDRESS		= Attribute: Pattern generator table base address. \n
		  * SPRITEATTRSADDRESS	= Attribute: Sprite attribute table base address. \n
		  * SPRITEGENADDRESS	= Attribute: Sprite pattern generator table base address. \n
		  * TEXTCOLOR			= Attribute: Text foreground color. \n
		  * BACKDROPCOLOR		= Attribute: Backdrop color. \n
		  * COLLISION			= Attribute: Whether a sprite collision is latched. \n
		  * FIFTHSPRITE			= Attribute: Whether a fifth sprite on a line is latched. \n
		  * FIFTHSPRITENOTDRAWN	= Attribute: Index of the first sprite rejected on a line. \n
		  * VDPSpritesInfo		= InfoStructure: Information about the active sprites. \n
		  * CONTROLREGISTERS	= Attribute: Values written to VDP registers R0 to R7. \n
		  * STATUS				= Attribute: Status register value without read side effects. \n
		  * CONTROLPORTLATCHED	= Attribute: Whether the first control-port byte is latched. \n
		  * CONTROLPORTFIRSTBYTE = Attribute: First byte currently latched at the control port. \n
		  * READWRITEADDRESS	= Attribute: Address used by the next VRAM data access. \n
		  * READAHEADBUFFER		= Attribute: Current VRAM read-ahead buffer. \n
		  * BYTES				= Attribute: Video RAM.
		  */
		virtual MCHEmul::InfoStructure getInfoStructure () const override;
		/** To get information about the structure of the sprites. 
			The sumber of the sprites is from 1 to 32. \n
			If there were not sprites listed, all will be included. */
		MCHEmul::InfoStructure getSpritesInfoStructure (const std::vector <size_t>& nS) const;
		/** To get info about all sprites. */
		MCHEmul::InfoStructure getSpritesInfoStructure () const
							{ return (getSpritesInfoStructure ({ })); }

		// To get info about the VRAM...
		// No boundaries checks are done...
		/** To get the content of the pattern name table. \n
			The information finally retrieved will depend on the active graphical mode. */
		std::vector <MCHEmul::UByte> patternNameTableSnapShot () const
							{ return (videoData (_nameAddress, 
								(size_t) (_graphicMode == _TEXTMODE) ? (40 * 24) : (32 * 24))); }
		/** To get the information about the pattern generation table. \n
			The information finally collected will depend on the active graphical mode . */
		std::vector <MCHEmul::UByte> patternGenerationTableSnapShot () const;
		/** To get the information about the color name table. \n
			The information finally collected will depend on the active graphical mode . \n
			In the TextMode the color are not used, and in the multicolor mode the table 
			defining the colort is the pattern generation one... */
		std::vector <MCHEmul::UByte> colorNameTableSnapShot () const;
		/** To get an snapshot of the sprite definition. 
			No boundaries limits are done. \n
			The number of the sprite is from 1 to 32. */
		MCHEmul::Strings spriteDrawSnapShot (size_t nS) const
							{ return (readSpriteDefinition ((unsigned char) (nS - 1)).spriteDrawSnapShot ()); }
		/** To get a snapshot of a set of sprites.
			When parameter = empty means all sprites. */
		MCHEmul::Strings spritesDrawSnapShot (const std::vector <size_t>& nS = { }) const;

		protected:
		// This methods are directly invoked when the registers are accesible from a memory position
		// They are also invoked from other methods defined above...
		// ....when the registers are accesible from ports...
		// When a value is set/read to a internal register the MODE pin of the chip is important
		// This PIN says whether the byte that ise been sent is data or simply an instruction
		// This situation is not simulated in the Chip!
		virtual void setValue (size_t p, const MCHEmul::UByte& v) override;
		virtual const MCHEmul::UByte& readValue (size_t p) const override;
		virtual const MCHEmul::UByte& peekValue (size_t p) const override;

		/** Used from the methods above from different places. */
		inline void incrementReadWriteAddress () const;
		/** Recalculates the active graphic mode from the M1, M2 and M3 bits. */
		void actualizeGraphicMode ();

		void initializeInternalValues ();

		// Manage the internal registers of the chip...
		// The internal behaviour of the chip is controlled using the internal control registers...
		// The number of internal registers finally used, depends on the type of TEXASINSTRUMENTS (Generation).
		// However it is backwards compatible always.
		// None of both is accesible from outside!
		/** Sets the value of a register. 
			The internal registers can not be read, just set. */
		void setControlRegister (unsigned char rId, const MCHEmul::UByte& v);
		/** To get the status register. 
			When reading several internal bits are set back to initial values. 
			The status register can not be set just read. */
		MCHEmul::UByte readStatus () const;
		/** To peek the value of an internal control register. */
		const MCHEmul::UByte& peekControlRegister (unsigned char rId) const
							{ return (_controlRegisters [(size_t) rId]); } // NO boundary check is done...
		/** Peek the status but doesn't change the value of it. */
		MCHEmul::UByte peekStatus () const;

		/** Executed when the _graphicMode is changed. 
			It can be overloaded because the more complex versions of the TMS99xxFamily allow more screen modes. */
		void setGraphicMode (unsigned char gM);
		/** Which is the graphic mode. */
		unsigned char graphicMode () const
							{ return (_graphicMode); }

		// Internal methods invoked from the chip when some circunstances are detected...
		// That the reason to define them protected, and to declare TMS99xxFamily as a friend class...
		bool launchScreenUpdateInterrupt () const
							{ return (_launchScreenUpdateInterrupt); }
		bool spriteCollisionDetected () const // To know the value...
							{ return (_spriteCollisionDetected); }
		void setSpriteCollisionDetected (bool cD)
							{ _spriteCollisionDetected = cD; }
		bool fifthSpriteDetected () const // To know the value...
							{ return (_fifthSpriteDetected); }
		void setFifthSpriteDetected (bool fD)
							{ _fifthSpriteDetected = fD;  }
		void setFifthSpriteNotDrawn (unsigned char sN)
							{ _fifthSpriteNotDrawn = sN; }
		bool screenUpdateHappen () const
							{ return (_screenUpdateHappen); }
		void setScreenUpdateHappen ()
							{ _screenUpdateHappen = true; }
	
		// Mamaging the info of the sprites...
		/** Read the information of the sprite received as parameter. 
			The number of the sprite is from 0 to 31. */
		inline SpriteDefinition readSpriteAttributes (unsigned char nS) const;
		inline MCHEmul::Address spritePatternAddress (const SpriteDefinition& sprite) const;
		inline SpriteDefinition readSpriteDefinition (unsigned char nS) const;

		protected:
		/** Read the memory with new data if needed...
			...it will depend on the graphical mode. \n
			The method returns the element in the name pattern table (if makes sense),
			the element in the pattern generation table (if makes sense) 
			and the element in the color name table (again if it makes sense), in the form of a tuple... */
		std::tuple <MCHEmul::UByte, MCHEmul::UByte, MCHEmul::UByte> 
			readGraphicInfo (unsigned short x, unsigned short y);
		/** Calculates the pattern generator byte address used by Graphics II mode.
			In this mode, R4 is not just a table base: bit 2 selects the 8K half of VRAM,
			and bits 0 and 1 work as masks that decide whether the second and third
			screen thirds use their own 2K pattern blocks or mirror the first one. */
		inline MCHEmul::Address graphicIIPatternGeneratorAddress (unsigned char pN, unsigned short y) const;
		/** Calculates the color table byte address used by Graphics II mode.
			In this mode, R3 is not just a table base: bit 7 selects the 8K half of VRAM,
			and bits 0 to 6 work as masks over the logical color-table offset. */
		inline MCHEmul::Address graphicIIColorAddress (unsigned char pN, unsigned short y) const;

		// Implememtation...
		/** To control which is the status of the access to the VRAM. */
		enum class VRAMAccess { _NONE, _READ, _WRITE };
		inline void requestVRAMAccess (VRAMAccess access) const;
		inline void completePendingVRAMAccess ();

		protected:
		/** The Video RAM is stored inside of the TMS99xxFamily. \n
			And its size can vary depending on the generation of TEXASINSTRUMENTS. \n
			The basic size is 16k. \n
			The way that amount is stored will depend on the specfic TMS99xxFamily manufacturer,
			but it ise not important regarding the simulation. */
		std::vector <MCHEmul::UByte> _videoMemory;

		// The important control attributes of the chip...
		/** The SCREEN mode. It would be different depending on the TEXASINSTRUMENTS version... */
		unsigned char _graphicMode;
		/** Enables or not the external video input. */
		bool _externalVideo;
		/** The size of the memory: 4/16k. In TEXASINSTRUMENTS this bit has no effect. */
		bool _16k;
		/** Whether the screen is blank or not. The sprites ar off when set. */
		bool _blankScreen;
		/** Whether the sprites are 16 x 16 or 8 x 8 pixels-wide. */
		bool _sprites16pixels;
		/** Sprites enlarged? */
		bool _spritesEnlarged;
		/** Generate interrupts at the end of the raster?. Yes when set. */
		bool _launchScreenUpdateInterrupt;
		/** Name table address. */
		MCHEmul::Address _nameAddress;
		/** Color table address. */
		MCHEmul::Address _colorAddress;
		/** Pattern's table address. */
		MCHEmul::Address _patternAddress;
		/** Sprites' attributes table address. */
		MCHEmul::Address _spriteAttrsAddress;
		/** Sprites' generator. */
		MCHEmul::Address _spriteGenAddress;
		/** Text color. */
		unsigned char _textColor;
		/** Back drop color (background). */
		unsigned char _backdropColor;
		/** Same info than above but per byte. */
		std::vector <MCHEmul::UByte> _controlRegisters;

		// To reflect that something has happen!
		// These bits are managed from the chip...
		/** To detect or not the collision among sprites. */
		mutable bool _spriteCollisionDetected;
		/** To detect the situation that the 5 sprite not drawn in the same row is detected. */
		mutable bool _fifthSpriteDetected;
		/** Fifth sprite (number from 0 to 31) not drawn when the detection of this situation is active. */
		mutable unsigned char _fifthSpriteNotDrawn;
		/** Screen update interruption generated. */
		mutable bool _screenUpdateHappen;

		// Implementation
		/** In which moment of the use of the port 0x99 is the operation. */
		mutable bool _99setOnce;
		/** The value of the first access to the video 0x99. */
		MCHEmul::UByte _99firstAccessValue;
		/** The address where the next read/write operation will be executed over. */
		mutable MCHEmul::Address _readWriteAddress;
		/** Data visible at the CPU data port. A write loads it immediately.
			A read from VRAM replaces it when the prefetch completes. */
		mutable MCHEmul::UByte _readAheadBuffer;
	
		// Controlling the access to the data...
		/** Preparation delay of about 2 us at 10.74 MHz (TI data manual, section 2.1.5).
			Mode- and raster-dependent VRAM access windows are not included yet. */
		static constexpr unsigned int _VRAMPREPARATIONCYCLES = 22;
		mutable VRAMAccess _pendingVRAMAccess;
		mutable unsigned int _pendingVRAMCycles;
		MCHEmul::UByte _pendingVRAMWriteValue;
		/** The last value read. */
		mutable MCHEmul::UByte _lastValueRead;

		// Implementation
		/** All used when reading graphical information. */
		bool _dataRead;
		MCHEmul::Address _lastPatternNameTablePositionRead;
		MCHEmul::UByte _lastPatterNameValueRead; // In the last position...
		MCHEmul::Address _lastPatterGeneratorTablePositionRead;
		MCHEmul::UByte _lastPatternGeneratorValueRead; // In the last position...
		MCHEmul::Address _lastColorTablePositionRead;
		MCHEmul::UByte _lastColorValueRead; // In the last position...
	};

	// ---
	inline bool TMS99xxFamilyRegisters::SpriteDefinition::visibleAtVisibleLine 
		(unsigned short vL, unsigned short uB, size_t& dF) const
	{ 
		bool result = false;
		unsigned short en	= (_enlarged ? 1 : 0); // *2 when enlarged?
		unsigned short d	= (_16pixels ? 1 : 0); // *2 when 16pixels height?
		unsigned short mL	= 8 << (en + d); // Total height?

		// Sprites can be defined in a position before the visible position...
		// So the real position could be negative!...
		// When rL = uB, the rLN will be still - 1 = 255, that is the first visible position in a sprite...
		// When rl = uB - 7, there will be only one line visible (the last one).
		int vLN = (int) vL - (int) uB - 1;
		int pY = int ((_posY >= 223) ? (char) _posY /** Here become negative. */ : _posY);
		if (vLN >= pY && vLN < (pY + (int) mL))
		{ 
			result = true; 
			
			// Which is the byte visible,
			// The byte can vary from 0 to 15!
			// that takes into account when enlarged and 16pixels height together...
			// But could finally be 16 bytes more, depending on the position x!
			dF = (size_t) (((unsigned short) (vLN - pY)) >> en);
		}

		return (result); 
	}

	// ---
	inline bool TMS99xxFamilyRegisters::SpriteDefinition::visibleAtVisiblePosition
		(unsigned short vP, unsigned short lB, size_t& dP) const
	{
		bool result = false;

		unsigned short en	= (_enlarged ? 1 : 0); // *2 when enlarged?
		unsigned short d	= (_16pixels ? 1 : 0); // *2 when 16pixels width?
		unsigned short mP	= 8 << (en + d); // Total width?

		// Sprites can be defined in a position before the visible position...
		// So the real position could be negative!...
		// When the position of the sprite is 0 and early clock is set, 
		// the sprite will start to be drawn when rP is -32...
		int vPN = (int) vP - (int) lB; // The raster position, less the left border...
		int pX = (int) _posX - (_earlyClock ? 32 : 0); // The position of the border less 32...
		if (vPN >= pX && vPN < (pX + (int) mP))
		{
			result = true;

			// Which is the "bit" visible, that takes into account when enlarged...
			// The bit can vary from 0 to 15!
			// Starting from 0 in the left, and ending (if enlarged and expanded) with 31 in the right side!
			dP = ((1 << (3 + d)) - 1) - (size_t) (((unsigned short) (vPN - pX)) >> en);
		}

		return (result);
	}

	// ---
	inline void TMS99xxFamilyRegisters::clockVRAMAccess ()
	{
		if (_pendingVRAMAccess != VRAMAccess::_NONE && --_pendingVRAMCycles == 0)
			completePendingVRAMAccess ();
	}

	// ---
	inline void TMS99xxFamilyRegisters::incrementReadWriteAddress () const
	{
		_readWriteAddress += 1;
		if (_readWriteAddress.value () > 0x3fff) // If if out of the 16k, it starts back!
			_readWriteAddress -= _readWriteAddress.value ();
	}

	// ---
	inline TMS99xxFamilyRegisters::SpriteDefinition
		TMS99xxFamilyRegisters::readSpriteAttributes (unsigned char nS) const
	{
		SpriteDefinition result (nS);
		MCHEmul::Address address = _spriteAttrsAddress + (size_t) (nS << 2);

		result._posY = videoData (address).value ();
		result._posX = videoData (address + 1).value ();
		result._pattern = videoData (address + 2).value ();
		MCHEmul::UByte colorAndEarlyClock = videoData (address + 3);
		result._color = colorAndEarlyClock.value () & 0x0f;
		result._earlyClock = colorAndEarlyClock.bit (7);
		result._16pixels = _sprites16pixels;
		result._enlarged = _spritesEnlarged;

		return (result);
	}

	// ---
	inline MCHEmul::Address TMS99xxFamilyRegisters::spritePatternAddress
		(const SpriteDefinition& sprite) const
	{
		// A 16x16 sprite starts at a group of four consecutive patterns.
		return (_spriteGenAddress + (size_t)
			((sprite._16pixels ? (sprite._pattern & 0xfc) : sprite._pattern) << 3));
	}

	// ---
	inline TMS99xxFamilyRegisters::SpriteDefinition
		TMS99xxFamilyRegisters::readSpriteDefinition (unsigned char nS) const
	{
		SpriteDefinition result = readSpriteAttributes (nS);
		result._data = videoData (spritePatternAddress (result), result._16pixels ? 32 : 8);

		return (result);
	}

	// ---
	inline MCHEmul::Address TEXASINSTRUMENTS::TMS99xxFamilyRegisters::graphicIIPatternGeneratorAddress
		(unsigned char pN, unsigned short y) const
	{
		// In Graphics II there are 3 screen thirds of 64 lines each.
		// The logical table offset is:
		// - bits 11 and 12: screen third, from vertical position 0..63, 64..127, 128..191
		// - bits 3 to 10: pattern name * 8, because each pattern has 8 bytes
		// - bits 0 to 2: line inside the 8-byte pattern
		const unsigned int o =
			((unsigned int) (y & 0xc0) << 5) +
			((unsigned int) pN << 3) +
			(unsigned int) (y & 0x07);

		const unsigned int r4 = (unsigned int) _controlRegisters [4].value ();

		// R4 bit 2 selects the 8K half where the pattern generator table starts.
		// In address terms this is VRAM bit A13: 0x0000 or 0x2000.
		const unsigned int b = (r4 & 0x04) << 11;

		// R4 bits 0 and 1 are not a normal base in Graphics II.
		// They mask the logical third bits:
		// - bit 0 enables the second 2K block, lines 64..127
		// - bit 1 enables the third 2K block, lines 128..191
		// The low 11 bits are always kept because they select byte-within-2K.
		//
		// Examples:
		// - R4 = 03: mask 0x1fff, three independent 2K pattern blocks.
		// - R4 = 00: mask 0x07ff, all three screen thirds mirror the same 2K block.
		const unsigned int m = ((r4 & 0x03) << 11) | 0x07ff;

		return (MCHEmul::Address (2, b | (o & m)));
	}

	// ---
	inline MCHEmul::Address TEXASINSTRUMENTS::TMS99xxFamilyRegisters::graphicIIColorAddress
		(unsigned char pN, unsigned short y) const
	{
		// The logical color table offset has the same shape as the pattern
		// generator offset in Graphics II:
		// - screen third contributes the 2K block
		// - pattern name selects one of 256 entries
		// - vertical line inside the pattern selects the color byte for that line
		const unsigned int o =
			((unsigned int) (y & 0xc0) << 5) +
			((unsigned int) pN << 3) +
			(unsigned int) (y & 0x07);

		const unsigned int r3 = (unsigned int) _controlRegisters [3].value ();

		// R3 bit 7 selects the 8K half where the color table starts.
		// In the common MSX SCREEN 2 value R3 = ff, this puts the table at 0x2000.
		const unsigned int b = (r3 & 0x80) << 6;

		// R3 bits 0..6 form the mask applied to the logical color offset.
		// The low 6 bits are always kept because R3 starts masking at address bit A6.
		//
		// Examples:
		// - R3 = ff: mask 0x1fff, full 6K color table at 0x2000..0x37ff.
		// - R3 = 9f: mask 0x07ff, all three screen thirds share 0x2000..0x27ff.
		const unsigned int m = ((r3 & 0x7f) << 6) | 0x003f;

		return (MCHEmul::Address (2, b | (o & m)));
	}

	// ---
	inline void TMS99xxFamilyRegisters::requestVRAMAccess (VRAMAccess access) const
	{
		// The chip has one pending request. A replacement keeps the countdown
		// of the request already waiting for VRAM.
		if (_pendingVRAMAccess == VRAMAccess::_NONE)
			_pendingVRAMCycles = _VRAMPREPARATIONCYCLES;
		_pendingVRAMAccess = access;
	}

	// ---
	inline void TMS99xxFamilyRegisters::completePendingVRAMAccess ()
	{
		// Use the current 14-bit address and increment once per completed transfer.
		if (_pendingVRAMAccess == VRAMAccess::_READ)
			_readAheadBuffer = videoData (_readWriteAddress);
		else
			setVideoData (_readWriteAddress, _pendingVRAMWriteValue);

		incrementReadWriteAddress ();
		_pendingVRAMAccess = VRAMAccess::_NONE;
	}
}

#endif
  
// End of the file
/*@}*/
