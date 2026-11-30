/** \ingroup GENERALINSTRUMENTS */
/*@{*/

/**	
 *	@file	
 *	File: AY38910LibWrapper.hpp \n
 *	Framework: CPU Emulators library \n
 *	Author: Ignacio Cea Fornies (EMULATORS library) \n
 *	Creation Date: 01/06/2025 \n
 *	Description: AY38910 Chip Wrapper Emulation.
 *	Versions: 1.0 Initial
 */

#ifndef __GENERALINSTRUMENTS_AY38910LIBWRAPPER__
#define __GENERALINSTRUMENTS_AY38910LIBWRAPPER__

#include <CORE/incs.hpp>

namespace GENERALINSTRUMENTS
{
	/** The generic AY38910LibWrapper. \n
		The wrapper has been built only for the behaviour related with the sound,
		the ports are managed directly in the resgiters of the chip. */
	class AY38910LibWrapper : public MCHEmul::SoundLibWrapper
	{
		public:
		AY38910LibWrapper (const MCHEmul::Attributes attrs = { })
			: MCHEmul::SoundLibWrapper (attrs),
			  _lastValueRead (MCHEmul::UByte::_0)
							{ setClassName ("AY38910LibWrapper"); }

		virtual void setValue (size_t p, const MCHEmul::UByte& v)
							{ /** do nothing. */ }
		virtual const MCHEmul::UByte& readValue (size_t p) const
							{ return (_lastValueRead); }
		/** Like the previous one but not affecting the value. */
		virtual const MCHEmul::UByte& peekValue (size_t p) const
							{ return (readValue (p)); }

		/**
		  *	The name of the fields are: \n
		  * The attributes and infostructures of the parent class, plus: \n
		  * VOICES	= InfoStructure: Information about the three AY sound channels.
		  */
		virtual MCHEmul::InfoStructure getInfoStructure () const override;
		/** To get information about the voices from then wrapper. \n
			That infomation is not neccesary stored in the registers. */
		virtual MCHEmul::InfoStructure getVoiceInfoStructure (unsigned char nV) const = 0;

		protected:
		// Implementation
		mutable MCHEmul::UByte _lastValueRead;
	};

	/** A very simple wrapper trying to emulate 
		all voices in the simpliest way possible. \n
		All programmed by ICF after reading several articles about!!! */
	class AY38910SimpleLibWrapper final : public AY38910LibWrapper
	{
		public:
		/** 
		  *	Constructor.
		  *	@param cF	Chip frequency (sound) in clocks / second.
		  *				In a MXS1 e,g, the speed of this chip is half the speed of the CPU...
		  *				This is also the speed used to calculate the waveforms. \n
		  * @param sF	Sampling frequency in samples / second. It cannot be 0.
		  */
		AY38910SimpleLibWrapper (unsigned int cF, unsigned int sF);

		virtual void setValue (size_t p, const MCHEmul::UByte& v) override;
		virtual const MCHEmul::UByte& readValue (size_t p) const override;
		virtual const MCHEmul::UByte& peekValue (size_t p) const override
							{ return (_registers [p % 0x10]); }

		virtual void initialize () override;

		virtual bool getData (MCHEmul::CPU *cpu, MCHEmul::UBytes& dt) override;

		/**
		  *	The name of the fields are: \n
		  * The attributes and infostructures of the parent class, plus: \n
		  * CHIPFREQUENCY		= Attribute: AY clock frequency in cycles per second. \n
		  * SAMPLINGFREQUENCY	= Attribute: Output sampling frequency in samples per second. \n
		  * CONTROLREGISTERS	= Attribute: Values of the 16 internal AY registers. \n
		  * CHANNELS			= InfoStructure: Mixer and volume state of the three AY channels. \n
		  * AY38910Envelope		= InfoStructure: State of the shared AY envelope.
		  */
		virtual MCHEmul::InfoStructure getInfoStructure () const override;

		virtual MCHEmul::InfoStructure getVoiceInfoStructure (unsigned char nV) const override
							{ return ((nV < 3) ? _voices [nV] -> getInfoStructure () : MCHEmul::InfoStructure ()); }

		private:
		// To simplify the management of periods and frequecy 
		// when the registers are managed...
		inline unsigned int tonePeriod (unsigned char fR, unsigned char cR) const;
		inline unsigned int envelopePeriod () const;
		inline unsigned int noisePeriod () const;
		void clockGenerators ();

		private:
		unsigned int _chipFrequency;
		unsigned int _samplingFrequency;

		/** The envelope of the chip is different that a classic ADSR. */
		class Envelope final : public MCHEmul::SoundEnvelope
		{
			public:
			/** The type of wave the system is reproducing. */
			enum class Type
			{
				_TYPE0  = 0,
				_TYPE1  = 1,
				_TYPE2  = 2,
				_TYPE3  = 3,
				_TYPE4  = 4,
				_TYPE5  = 5,
				_TYPE6  = 6,
				_TYPE7  = 7,
				_TYPE8  = 8,
				_TYPE9  = 9,
				_TYPE10 = 10,
				_TYPE11 = 11,
				_TYPE12 = 12,
				_TYPE13 = 13,
				_TYPE14 = 14,
				_TYPE15 = 15
			};

			friend AY38910SimpleLibWrapper;

			/** Starts in shape 0 at the minimum envelope period. */
			Envelope (unsigned int cF);

			/** Change the type of envelope drawn. \n
				Any type the envelope form is changed, the sequence starts back. */
			Type type () const
							{ return (_type); }
			void setType (Type t);
			/** Same, but from the value of a register directly...
				Transmit the changes directly to the previous method. */
			void setType (const MCHEmul::UByte& v)
							{ setType (Type (v.value () & 0x0f)); }

			/** Equivalent frequency of a complete 16-level ramp. */
			double frequency () const
							{ return ((double) (_chipFrequency) / (16.0 * _cyclesPerEnvelopeStep)); }
			/** Sets the effective 16-bit period after decoding registers 11 and 12. */
			void setPeriod (unsigned int period);

			virtual void setStart (bool s) override;
			virtual void initialize () override;
			virtual void initializeInternalCounters () override
							{ _counterCyclesPerEnvelopeStep = 0; }

			virtual void clock (unsigned int nC = 1) override;
			virtual double envelopeData () const override
							{ return (!_active ? 1.0f : ((double) _level / 15.0f)); }

			/**
			  *	The name of the fields are: \n
			  * The attributes and infostructures of the parent class, plus: \n
			  * TYPE			= Attribute: Envelope shape number from 0 to 15. \n
			  * CONTINUE		= Attribute: Continue bit of the envelope shape. \n
			  * ATTACK		= Attribute: Attack bit of the envelope shape. \n
			  * ALTERNATE	= Attribute: Alternate bit of the envelope shape. \n
			  * HOLD			= Attribute: Hold bit of the envelope shape. \n
			  * LEVEL		= Attribute: Current envelope level from 0 to 15. \n
			  * DIRECTION	= Attribute: Current level direction, either -1 or 1. \n
			  * HOLDING		= Attribute: Whether the envelope has reached a held state. \n
			  * FREQUENCY	= Attribute: Equivalent 16-level ramp frequency in hertz. \n
			  * CYCLESPERSTEP = Attribute: AY cycles needed for one envelope step.
			  */
			virtual MCHEmul::InfoStructure getInfoStructure () const override;

			private:
			inline void decodeType ();
			inline void restart ();
			inline void advanceLevel ();

			private:
			// Implementation
			/** The type of envelope wave. */
			Type _type;
			/** Shape bits from register 13. */
			bool _continue;
			bool _attack;
			bool _alternate;
			bool _hold;
			/** Current 4-bit AY envelope level. */
			unsigned char _level;
			/** Increment or decrement applied to the envelope level. */
			int _direction;
			bool _holding;
			unsigned int _cyclesPerEnvelopeStep;
			unsigned int _counterCyclesPerEnvelopeStep;
		};

		/** Square wave driven by the AY tone counter. */
		class ToneWave final : public MCHEmul::SoundWave
		{
			public:
			ToneWave (unsigned int cF);

			void setPeriod (unsigned int period);

			virtual void initialize () override;
			virtual void initializeInternalCounters () override;
			virtual void clock (unsigned int nC = 1) override;
			virtual double clockValue () const override
							{ return ((_high ? 0.0 : 0.5) + (double) (_elapsedCycles) / (2.0 * _halfPeriodCycles)); }
			virtual double data () const override
							{ return (!_active ? 0.0 : (_high ? 1.0 : -1.0)); }
			virtual MCHEmul::InfoStructure getInfoStructure () const override;

			private:
			unsigned int _halfPeriodCycles;
			unsigned int _elapsedCycles;
			bool _high;
		};

		/** An AY tone channel has one square wave. Noise and envelope are shared. */
		class Voice final : public MCHEmul::SoundVoice
		{
			public:
			Voice (int id, unsigned int cF);

			void setTonePeriod (unsigned int period)
							{ static_cast <ToneWave*> (wave (MCHEmul::SoundWave::Type::_SQUARE)) -> setPeriod (period); }

			/** To know the value of the oscilator behind.
				It is used sometimes for complex effects. \n
				It returns a number from 0 to 255 depending on the wave that is moving behind!. */
			unsigned char wavesClockValue () const
							{ return ((unsigned char) (waves ()[0] /** whatever. */ -> clockValue () * 255)); }
			bool wavesClockRestarted () const
							{ bool r = true; 
							  for (auto i : waves ()) r &= i -> clockRestarted (); /** One will be enought, but just to set all rest to 0. */
							  return (r); }
			unsigned char oscillatorValue () const
							{ return (MCHEmul::normalizedSoundSampleToU8 (wavesData ())); }

			/**
			  *	The name of the fields are: \n
			  * The attributes and infostructures of the parent class, plus: \n
			  * WAVEACTIVE		= Attribute: Tone waveform index, always 0 for square. \n
			  * WAVESCLOCKVALUE	= Attribute: Current waveform clock value from 0 to 255. \n
			  * OSCILLATORVALUE	= Attribute: Current normalized oscillator value from 0 to 255.
			  */
			virtual MCHEmul::InfoStructure getInfoStructure () const override;

		};

		/** Three tone channels. Register 7 gates the shared noise generator into each channel. */
		MCHEmul::SoundVoices _voices;
		Envelope _envelope; // The envelope affects, all voices at the same time...
		bool _useEnvelope [3]; // To determine whether the envelope has to be used or not...
		bool _toneDisabled [3]; // Tone mixer bits. true when the channel tone is disabled...
		bool _noiseDisabled [3]; // Noise mixer bits. true when the common noise is disabled for the channel...
		double _volumen [3]; // The volumen can be between 0 and 1, per voice...

		/** The registers used by the AY38910. */
		std::vector <MCHEmul::UByte> _registers;

		// Implementation
		/** Tone and noise counters share a chip-clock divider. */
		static constexpr unsigned int _GENERATORCLOCKDIVIDER = 8;
		unsigned int _generatorClockCount;
		/** Effective period from R6. */
		unsigned int _noiseDividerPeriod;
		/** State of the programmable noise period counter. */
		unsigned int _noisePeriodCount;
		/** The LFSR advances once every two terminal counts. */
		bool _noiseHalfPeriod;
		/** The shared 17-bit shift register. Bit 0 feeds the mixer. */
		unsigned int _noiseLFSR;
		/** The number of cycles that a sample takes in the sound. */
		double _cyclesPerSample;
		/** Counter from 0 to _cyclesPerSample. */
		double _counterCyclesPerSample;
		/** Pole coefficient of the DC blocker at the output sample rate. */
		double _dcBlockCoefficient;
		/** Previous input and output samples of the DC blocker. */
		double _previousMix;
		double _previousOutput;
	};

	// ---
	inline unsigned int AY38910SimpleLibWrapper::tonePeriod (unsigned char fR, unsigned char cR) const
	{
		unsigned int period =
			(((unsigned int) (_registers [cR].value () & 0x0f)) << 8) |
			 ((unsigned int) _registers [fR].value ());
		// In the AY/YM tone generators, period 0 is treated as period 1.
		return (period == 0) ? 1 : period;
	}

	// ---
	// Like openMSX, treat R12:R11 = 0 as period 1 for the divider (16 PSG cycles per AY level).
	// The equivalence was measured on a YM2149 and is assumed here for the AY-3-8910.
	inline unsigned int AY38910SimpleLibWrapper::envelopePeriod () const
	{
		unsigned int period =
			(((unsigned int) _registers [0x0c].value ()) << 8) |
			 ((unsigned int) _registers [0x0b].value ());
		// Same defensive treatment: avoid zero divider.
		return (period == 0) ? 1 : period;
	}

	// ---
	inline unsigned int AY38910SimpleLibWrapper::noisePeriod () const
	{
		unsigned int period = (unsigned int) (_registers [0x06].value () & 0x1f);
		// Noise period 0 must not become a zero divider.
		return (period == 0) ? 1 : period;
	}

	// ---
	inline void AY38910SimpleLibWrapper::Envelope::decodeType ()
	{
		unsigned char t = (unsigned char) _type;

		_continue = ((t & 0x08) != 0);
		_attack = ((t & 0x04) != 0);
		_alternate = ((t & 0x02) != 0);
		_hold = ((t & 0x01) != 0);
	}

	// ---
	inline void AY38910SimpleLibWrapper::Envelope::restart ()
	{
		_direction = _attack ? 1 : -1;
		_level = _attack ? 0 : 15;
		_holding = false;
	}

	// ---
	inline void AY38910SimpleLibWrapper::Envelope::advanceLevel ()
	{
		if ((_direction < 0 && _level > 0) ||
			(_direction > 0 && _level < 15))
		{
			_level = (unsigned char) ((int) _level + _direction);

			return;
		}

		// If Continue is not set, the AY forces the envelope output to 0
		// after the first ramp, whatever Attack/Alternate/Hold were.
		if (!_continue)
		{
			_level = 0;
			_holding = true;

			return;
		}

		if (_hold)
		{
			if (_alternate)
				_level = (_direction < 0) ? 15 : 0;

			_holding = true;

			return;
		}

		if (_alternate)
			_direction = -_direction;
		else
			_level = _attack ? 0 : 15;
	}
}

#endif
  
// End of the file
/*@}*/
