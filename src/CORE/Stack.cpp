#include <CORE/Stack.hpp>

// ---
void MCHEmul::Stack::reset ()
{ 
	_position = _behaviour._fromBack 
		? ((_behaviour._maxSize == -1) 
			? (int) (_stackSize - 1) 
			: (_behaviour._maxSize - 1))
		: 0;

	_overflow = false; 

	_notUsed = true; // No elements considered so far at the beginning...
}

// ---
void MCHEmul::Stack::push (const MCHEmul::UBytes& v)
{
	if (_overflow)
		return;

	for (std::vector <MCHEmul::UByte>::const_iterator i = v.bytes ().begin (); 
			i != v.bytes ().end () && !_overflow; i++)
	{
		// When _position == -1, 
		// means that an overflow was detected previously, and then nothing can be done!
		// The overflow is only detected if configured, otherwise the pointer starts back
		if (!_overflow)
		{
			if (_behaviour._pointToEmpty)
			{
				keep (_baseAddress + (size_t) _position, (*i));
				if (_behaviour._fromBack) decrementStackBehaviourPosition ();
				else incrementStackBehaviourPosition (); // overflow could come here...
			}
			else
			{
				if (_behaviour._fromBack) decrementStackBehaviourPosition ();
				else incrementStackBehaviourPosition (); // overflow could come here...
				if (!_overflow)
					keep (_baseAddress + (size_t) _position, (*i));
			}
		}

		_notUsed = false; // already used once at least...
	}
}

// ---
MCHEmul::UBytes MCHEmul::Stack::pull (size_t nV)
{
	if (_overflow || _notUsed) // nothing can be pull when error || empty!
		return (MCHEmul::UBytes (std::vector <MCHEmul::UByte> (nV, MCHEmul::UByte::_0))); 

	std::vector <MCHEmul::UByte> dt = { };

	for (size_t i = 0; i < nV && !_overflow; i++)
	{
		// When _position == -1, 
		// means that an overflow was detected previously and then nothing can be done!
		// The overflow is only detected if configured, otherwise the pointer starts back
		if (!_overflow)
		{
			if (_behaviour._pointToEmpty)
			{
				if (_behaviour._fromBack) incrementStackBehaviourPosition ();
				else decrementStackBehaviourPosition (); // overflow could come here...
				if (!_overflow)
					dt.push_back (recover (_baseAddress + (size_t) _position));
			}
			else
			{
				dt.push_back (recover (_baseAddress + (size_t) _position));
				if (_behaviour._fromBack) incrementStackBehaviourPosition ();
				else decrementStackBehaviourPosition (); // overflow could come here...
			}
		}
	}

	// If the final situation of the stack is overflow, then a list of 0 data is returned, 
	// but the status of the stack is set to bad!
	return (_overflow 
		? MCHEmul::UBytes (std::vector <MCHEmul::UByte> (nV, MCHEmul::UByte::_0)) : MCHEmul::UBytes (dt));
}

// ---
MCHEmul::InfoStructure MCHEmul::Stack::getInfoStructure () const
{
	MCHEmul::InfoStructure result;

	result.add ("BASE",						_baseAddress);
	result.add ("SIZE",						_stackSize);
	result.add ("BACK",						_behaviour._fromBack );
	result.add ("LAST",						_behaviour._pointToEmpty );
	result.add ("OVERFLOW",					_overflow );
	result.add ("EMPTY",					_notUsed );
	result.add ("POSITION",					_position);
	result.add ("ADDRESS",					currentAddress ());

	return (result);
}
