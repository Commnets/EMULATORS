#include <GENERALINSTRUMENTS/AY38910/AY38910LibWrapper.hpp>
#include <cmath>

// ---
MCHEmul::InfoStructure GENERALINSTRUMENTS::AY38910LibWrapper::getInfoStructure () const
{
	MCHEmul::InfoStructure result = std::move (MCHEmul::SoundLibWrapper::getInfoStructure ());

	MCHEmul::InfoStructure vDt;
	for (unsigned char i = 0; i < 3; i++)
		vDt.add (std::to_string (i), std::move (getVoiceInfoStructure (i)));
	result.add ("VOICES", vDt);

	return (result);
}

// ---
MCHEmul::InfoStructure GENERALINSTRUMENTS::AY38910SimpleLibWrapper::getInfoStructure () const
{
	MCHEmul::InfoStructure result =
		std::move (GENERALINSTRUMENTS::AY38910LibWrapper::getInfoStructure ());

	std::vector <MCHEmul::UByte> cR
		(_registers.begin (), _registers.begin () + 0x10);
	MCHEmul::InfoStructure cDt;
	for (size_t i = 0; i < 3; i++)
	{
		MCHEmul::InfoStructure c;
		c.add ("ID",				(int) i);
		c.add ("USEENVELOPE",		_useEnvelope [i]);
		c.add ("TONEDISABLED",		_toneDisabled [i]);
		c.add ("NOISEDISABLED",		_noiseDisabled [i]);
		c.add ("VOLUME",			_volumen [i]);
		cDt.add (std::to_string (i), std::move (c));
	}

	result.add ("CHIPFREQUENCY",		_chipFrequency);
	result.add ("SAMPLINGFREQUENCY",	_samplingFrequency);
	result.add ("CONTROLREGISTERS",		std::move (cR));
	result.add ("CHANNELS",				std::move (cDt));
	result.add ("AY38910Envelope",		std::move (_envelope.getInfoStructure ()));

	return (result);
}

// ---
GENERALINSTRUMENTS::AY38910SimpleLibWrapper::AY38910SimpleLibWrapper (unsigned int cF, unsigned int sF)
	: GENERALINSTRUMENTS::AY38910LibWrapper (
		{
			{ "Name", "SimpleAY38910" },
			{ "Programer", "Ignacio Cea" },
			{ "Year", "2025" }
		}),
	  _chipFrequency (cF), _samplingFrequency (sF),
	  _voices (
		{ new GENERALINSTRUMENTS::AY38910SimpleLibWrapper::Voice (0, cF), 
		  new GENERALINSTRUMENTS::AY38910SimpleLibWrapper::Voice (1, cF), 
		  new GENERALINSTRUMENTS::AY38910SimpleLibWrapper::Voice (2, cF) }),
	  _envelope (cF),
	  _useEnvelope { false, false, false },
	  _toneDisabled { false, false, false },
	  _noiseDisabled { false, false, false },
	  _volumen { 0.0f, 0.0f, 0.0f },
	  _registers (std::vector <MCHEmul::UByte> (0x20, MCHEmul::UByte::_0)),
	  _generatorClockCount (0),
	  _noiseDividerPeriod (1),
	  _noisePeriodCount (0),
	  _noiseHalfPeriod (false),
	  _noiseLFSR (1),
	  _cyclesPerSample ((double) cF / (double (sF))), // It doesn't change ever...
	  _counterCyclesPerSample (0.0f),
	  _dcBlockCoefficient (std::exp (-6.283185307179586 * 20.0 / (double) (sF))), // exp(-2*pi*20Hz/sampleRate)
	  _previousMix (0.0),
	  _previousOutput (0.0)
{ 
	// The tone oscillators run even when the mixer gates their output off.
	_voices [0] -> wave (MCHEmul::SoundWave::Type::_SQUARE) -> setActive (true);
	_voices [1] -> wave (MCHEmul::SoundWave::Type::_SQUARE) -> setActive (true);
	_voices [2] -> wave (MCHEmul::SoundWave::Type::_SQUARE) -> setActive (true);
	// The envelope is always active. It control depends on other internal variable (_useEnvelope)
	_envelope.setActive (true);
}

// ---
void GENERALINSTRUMENTS::AY38910SimpleLibWrapper::setValue
	(size_t p, const MCHEmul::UByte& rawValue)
{
	// Unimplemented bits read back as zero on the AY-3-8910.
	static constexpr unsigned char registerMasks [0x10] =
	{
		0xff, 0x0f, 0xff, 0x0f, 0xff, 0x0f, 0x1f, 0xff,
		0x1f, 0x1f, 0x1f, 0xff, 0xff, 0x0f, 0xff, 0xff
	};

	size_t pp = p % 0x10;
	const MCHEmul::UByte v (rawValue.value () & registerMasks [pp]);
	_registers [pp] = v;

	switch (pp)
	{
		// Fine & Coarse Tune Register Voice 0
		case 0x00:
		case 0x01:
			{
				static_cast <Voice*> (_voices [0]) -> setTonePeriod (tonePeriod (0x00, 0x01));
			}

			break;

		// Fine & Coarse Tune Register Voice 1
		case 0x02:
		case 0x03:
			{
				static_cast <Voice*> (_voices [1]) -> setTonePeriod (tonePeriod (0x02, 0x03));
			}

			break;

		// Fine & Coarse Tune Register Voice 2
		case 0x04:
		case 0x05:
			{
				static_cast <Voice*> (_voices [2]) -> setTonePeriod (tonePeriod (0x04, 0x05));
			}

			break;

		// Noise Generator Control Register
		case 0x06:
			{
				// R6 changes the threshold, preserving both counters and the LFSR.
				_noiseDividerPeriod = noisePeriod ();
			}

			break;

		// Mixer Control I/O Enable Register
		case 0x07:
			{
				// Mixer register. Bits are inverted: 0 enables tone/noise output.
				_toneDisabled  [0] = v.bit (0);
				_toneDisabled  [1] = v.bit (1);
				_toneDisabled  [2] = v.bit (2);
				_noiseDisabled [0] = v.bit (3);
				_noiseDisabled [1] = v.bit (4);
				_noiseDisabled [2] = v.bit (5);
				// Bits 6 and 7 configure the generic I/O ports and have no audible effect.
			}

			break;

		// Amplitude Control Register Voice 0
		// In the Yamaha documentation this register is called R10 instead of R08
		case 0x08:
			{
				// When the bit 4 is false, the "manual" volumen will be taken into account...
				// ...otherwise the final volumen will rely in the envelope definition, 
				// so here is 1.0 (to do not affect!)...
				_volumen [0] = !v.bit (4) ? ((double) (v.value () & 0x0f) / 15.0f) : 1.0f;
				// Bit 4 do activate or desactivate the envelope really...
				_useEnvelope [0] = v.bit (4);
			}

			break;

		// Amplitude Control Register Voice 1
		// In the Yamaha documentation this register is called R11 instead of R09
		case 0x09:
		{
				_volumen [1] = !v.bit (4) ? ((double) (v.value () & 0x0f) / 15.0f) : 1.0f;
				_useEnvelope [1] = v.bit (4);
		}

		break;

		// Amplitude Control Register Voice 2
		// In the Yamaha documentation this register is called R12 instead of R10
		case 0x0a:
		{
				_volumen [2] = !v.bit (4) ? ((double) (v.value () & 0x0f) / 15.0f) : 1.0f;
				_useEnvelope [2] = v.bit (4);
		}

		break;

		// Envelope Period Control Register 1 & 2
		// In the Yamaha documentation this register is called R13/R14 instead of R11/R12
		case 0x0b:
		case 0x0c:
			{
				_envelope.setPeriod (envelopePeriod ());
			}

			break;

		// Envelope Shape/Cycle Control Register
		// In the Yamaha documentation this register is called R15 instead of R13
		case 0x0d:
			{
				_envelope.setType (v);
			}

			break;

		// TODO The rest...

		default:
			break;
	}
}

// ---
const MCHEmul::UByte& GENERALINSTRUMENTS::AY38910SimpleLibWrapper::readValue (size_t p) const
{ 
	size_t pp = p % 0x10;

	MCHEmul::UByte result = MCHEmul::PhysicalStorage::_DEFAULTVALUE;

	switch (pp)
	{
		case 0x00:
		case 0x01:
		case 0x02:
		case 0x03:
		case 0x04:
		case 0x05:
		case 0x06:
		case 0x07:
		case 0x08:
		case 0x09:
		case 0x0a:
		case 0x0b:
		case 0x0c:
		case 0x0d:
			{
				result = _registers [pp];
			}

			break;

		// The rest of the registers are write only,
		// ...so reading it gets back 0!
		default:
			result = MCHEmul::UByte::_0;
			break;
	}

	return (_lastValueRead = result);
}

// ---
void GENERALINSTRUMENTS::AY38910SimpleLibWrapper::initialize ()
{ 
	AY38910LibWrapper::initialize ();

	_counterCyclesPerSample = 0.0f;
	_previousMix = 0.0;
	_previousOutput = 0.0;

	// Reset the tone oscillators to their minimum period.
	for (auto i : _voices)
		i -> initialize ();

	// SoundVoice::initialize() deactivates the waves.
	_voices [0] -> wave (MCHEmul::SoundWave::Type::_SQUARE) -> setActive (true);
	_voices [1] -> wave (MCHEmul::SoundWave::Type::_SQUARE) -> setActive (true);
	_voices [2] -> wave (MCHEmul::SoundWave::Type::_SQUARE) -> setActive (true);

	// All registers are 0 by default...
	_registers = std::vector <MCHEmul::UByte> (0x20, MCHEmul::UByte::_0); 
	_generatorClockCount = 0;
	_noiseDividerPeriod = noisePeriod ();
	_noisePeriodCount = 0;
	_noiseHalfPeriod = false;
	_noiseLFSR = 1;

	for (size_t i = 0; i < 3; i++) 
	{
		_useEnvelope [i] = false;
		_toneDisabled [i] = false;
		_noiseDisabled [i] = false;
		_volumen [i] = 0.0f;
	}

	_envelope.initialize ();
	_envelope.setPeriod (envelopePeriod ());
}

// ---
bool GENERALINSTRUMENTS::AY38910SimpleLibWrapper::getData (MCHEmul::CPU *cpu, MCHEmul::UBytes& dt)
{
	bool result = false;

	_envelope.clock (); // just one...
	clockGenerators ();

	_counterCyclesPerSample += 1.0;
	if ((result = 
			(_cyclesPerSample > 0.0f &&
			 _counterCyclesPerSample >= _cyclesPerSample)))
	{
		_counterCyclesPerSample = 
			std::fmod (_counterCyclesPerSample, _cyclesPerSample);

		const bool noiseHigh = (_noiseLFSR & 1u) != 0;
		double mix = 0.0;
		for (size_t i = 0; i < 3; i++)
		{
			// A disabled generator supplies a high level to the mixer gate.
			const bool toneHigh = _toneDisabled [i] ||
				(_voices [i] -> wave (MCHEmul::SoundWave::Type::_SQUARE) -> data () >= 0.0);
			if (toneHigh && (_noiseDisabled [i] || noiseHigh))
				mix += _volumen [i] * (_useEnvelope [i] ? _envelope.envelopeData () : 1.0);
		}

		// A fixed gain keeps one channel's level independent of the others' R7 bits.
		mix /= 3.0;

		// Remove steady DC with a 20 Hz output high-pass. Volume and envelope
		// changes still reach the output when both generators are disabled.
		const double sample = mix - _previousMix + _dcBlockCoefficient * _previousOutput;
		_previousMix = mix;
		_previousOutput = sample;

		dt = MCHEmul::UBytes ({ MCHEmul::normalizedSoundSampleToU8 (sample) });
	}

	return (result);
}

// ---
void GENERALINSTRUMENTS::AY38910SimpleLibWrapper::clockGenerators ()
{
	if (++_generatorClockCount < _GENERATORCLOCKDIVIDER)
		return;

	_generatorClockCount = 0;
	for (auto* voice : _voices)
		voice -> clock (_GENERATORCLOCKDIVIDER);

	if (++_noisePeriodCount < _noiseDividerPeriod)
		return;

	_noisePeriodCount = 0;
	_noiseHalfPeriod = !_noiseHalfPeriod;
	if (_noiseHalfPeriod)
		return;

	// Bits 0 and 3 feed back into bit 16. Bit 0 is the mixer output.
	const unsigned int feedback = (_noiseLFSR ^ (_noiseLFSR >> 3)) & 1u;
	_noiseLFSR = (_noiseLFSR >> 1) | (feedback << 16);
}

// ---
GENERALINSTRUMENTS::AY38910SimpleLibWrapper::Envelope::Envelope (unsigned int cF)
	: MCHEmul::SoundEnvelope (cF),
	  _type (GENERALINSTRUMENTS::AY38910SimpleLibWrapper::Envelope::Type::_TYPE0),
	  _continue (false),
	  _attack (false),
	  _alternate (false),
	  _hold (false),
	  _level (15),
	  _direction (-1),
	  _holding (false),
	  _cyclesPerEnvelopeStep (16),
	  _counterCyclesPerEnvelopeStep (0)
{
	setClassName ("AY38910Envelope"); 

	decodeType ();
	restart ();
}

// ---
// Every R13 write restarts the shape and cancels Hold, even if the value is unchanged.
// Keep the divider phase as openMSX does, based on YM2149 measurements.
// This AY model advances 16 levels directly. openMSX uses two internal steps per AY level.
void GENERALINSTRUMENTS::AY38910SimpleLibWrapper::Envelope::setType (
	GENERALINSTRUMENTS::AY38910SimpleLibWrapper::Envelope::Type t)
{
	_type = t;

	decodeType ();
	restart ();
}

// ---
void GENERALINSTRUMENTS::AY38910SimpleLibWrapper::Envelope::setPeriod
	(unsigned int period)
{
	// Each AY level takes 16 PSG cycles per period unit. The factor of 256
	// applies to the entire 16-level ramp.
	_cyclesPerEnvelopeStep = 16 * period;

	// A shorter period can bring the next step forward without replaying steps.
	if (_counterCyclesPerEnvelopeStep >= _cyclesPerEnvelopeStep)
		_counterCyclesPerEnvelopeStep = _cyclesPerEnvelopeStep - 1;
}

// ---
void GENERALINSTRUMENTS::AY38910SimpleLibWrapper::Envelope::setStart (bool s)
{
	if (s)
	{
		initializeInternalCounters ();
		restart ();
	}
	else
		_holding = true;
}

// ---
void GENERALINSTRUMENTS::AY38910SimpleLibWrapper::Envelope::initialize ()
{
	_type = GENERALINSTRUMENTS::AY38910SimpleLibWrapper::Envelope::Type::_TYPE0;
	_cyclesPerEnvelopeStep = 16;

	decodeType ();
	initializeInternalCounters ();
	restart ();
}

// ---
void GENERALINSTRUMENTS::AY38910SimpleLibWrapper::Envelope::clock (unsigned int nC)
{
	if (nC == 0 || !_active)
		return;

	_counterCyclesPerEnvelopeStep += nC;
	while (_counterCyclesPerEnvelopeStep >= _cyclesPerEnvelopeStep)
	{
		// Holding freezes the level, but the divider keeps its phase for R13.
		if (_holding)
		{
			_counterCyclesPerEnvelopeStep %= _cyclesPerEnvelopeStep;
			return;
		}

		_counterCyclesPerEnvelopeStep -= _cyclesPerEnvelopeStep;
		advanceLevel ();
	}
}

// ---
MCHEmul::InfoStructure GENERALINSTRUMENTS::AY38910SimpleLibWrapper::Envelope::getInfoStructure () const
{
	MCHEmul::InfoStructure result = MCHEmul::SoundEnvelope::getInfoStructure ();

	result.add ("TYPE", (int) _type);
	result.add ("CONTINUE", _continue);
	result.add ("ATTACK", _attack);
	result.add ("ALTERNATE", _alternate);
	result.add ("HOLD", _hold);
	result.add ("LEVEL", (int) _level);
	result.add ("DIRECTION", _direction);
	result.add ("HOLDING", _holding);
	result.add ("FREQUENCY", frequency ());
	result.add ("CYCLESPERSTEP", _cyclesPerEnvelopeStep);

	return (result);
}

// ---
GENERALINSTRUMENTS::AY38910SimpleLibWrapper::ToneWave::ToneWave (unsigned int cF)
	: MCHEmul::SoundWave (Type::_SQUARE, cF),
	  _halfPeriodCycles (_GENERATORCLOCKDIVIDER),
	  _elapsedCycles (0),
	  _high (false)
{
	setClassName ("SoundSquareWave");

	setPeriod (1);
}

// ---
void GENERALINSTRUMENTS::AY38910SimpleLibWrapper::ToneWave::setPeriod
	(unsigned int period)
{
	_halfPeriodCycles = _GENERATORCLOCKDIVIDER * period;
	_frequency = (double) (_chipFrequency) / (2.0 * _halfPeriodCycles);

	// Keep elapsed time. If it exceeds the new period, toggle once
	// at the next divider tick, preserving the divider phase.
	if (_elapsedCycles >= _halfPeriodCycles)
		_elapsedCycles = _halfPeriodCycles - _GENERATORCLOCKDIVIDER +
			(_elapsedCycles % _GENERATORCLOCKDIVIDER);
}

// ---
void GENERALINSTRUMENTS::AY38910SimpleLibWrapper::ToneWave::initialize ()
{
	MCHEmul::SoundWave::initialize ();
	initializeInternalCounters ();
	setPeriod (1);
}

// ---
void GENERALINSTRUMENTS::AY38910SimpleLibWrapper::ToneWave::initializeInternalCounters ()
{
	_elapsedCycles = 0;
	_high = false;
	_clockRestarted = false;
}

// ---
void GENERALINSTRUMENTS::AY38910SimpleLibWrapper::ToneWave::clock (unsigned int nC)
{
	unsigned int cyclesToToggle = _halfPeriodCycles - _elapsedCycles;
	if (nC < cyclesToToggle)
	{
		_elapsedCycles += nC;

		return;
	}

	unsigned int remainingCycles = nC - cyclesToToggle;
	if (!_high || remainingCycles >= _halfPeriodCycles)
		_clockRestarted = true;

	if (((remainingCycles / _halfPeriodCycles) & 1u) == 0)
		_high = !_high;

	_elapsedCycles = remainingCycles % _halfPeriodCycles;
}

// ---
MCHEmul::InfoStructure GENERALINSTRUMENTS::AY38910SimpleLibWrapper::ToneWave::getInfoStructure () const
{
	MCHEmul::InfoStructure result = MCHEmul::SoundWave::getInfoStructure ();
	result.add ("PULSEUP", 0.5);

	return (result);
}

// ---
GENERALINSTRUMENTS::AY38910SimpleLibWrapper::Voice::Voice (int id, unsigned int cF)
	: MCHEmul::SoundVoice (id, cF,
		{ new ToneWave (cF) }, nullptr, { })
{
	setClassName ("AY38910Voice");
}

// ---
MCHEmul::InfoStructure GENERALINSTRUMENTS::AY38910SimpleLibWrapper::Voice::getInfoStructure () const
{
	MCHEmul::InfoStructure result = 
		std::move (MCHEmul::SoundVoice::getInfoStructure ());
		
	result.add ("WAVEACTIVE",		std::to_string (0));
	result.add ("WAVESCLOCKVALUE",	(int) wavesClockValue ());
	result.add ("OSCILLATORVALUE",	(int) oscillatorValue ());
		
	return (result);
}
