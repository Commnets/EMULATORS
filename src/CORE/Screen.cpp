#include <CORE/Screen.hpp>
#include <CORE/GraphicalChip.hpp>
#include <CORE/SDLImage.hpp>
#include <cmath>
#include <limits>

// ---
MCHEmul::Screen::Screen (const std::string& n, int id, 
		unsigned int sc, unsigned int sr, double vFX, double vFY, double hz,
		const Attributes& attrs, void* nativeWindow)
	: MCHEmul::IODevice (MCHEmul::IODevice::Type::_OUTPUT, id, attrs),
	  _CRTActive (false), // It is not active by default...
	  _drawGrid (false), _gridColor (0),
	  _screenName (n), 
	  _screenColumns (sc), _screenRows (sr), _visibilityFactorX (vFX), _visibilityFactorY (vFY),
	  _hertzs (hz),
	  _clock ((unsigned int) hz,
		hz / (double) (unsigned int) hz),
	  _graphicalChip (nullptr),
	  _window (nullptr), _renderer (nullptr), _texture (nullptr),
	  _graphicsReady (false), _framePresented (false),
	  _graphicsDef (), _defaultGraphicDef () // Must be defined in every screen emulation is needed...
{
	assert (_hertzs > 0);

	setClassName ("Screen");

	if (nativeWindow == nullptr)
	{
#if MCHEMUL_SDL_VERSION == 2
		_window = SDL_CreateWindow (
			_screenName.c_str (), SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
			(int) ((double) _screenColumns * _visibilityFactorX),
			(int) ((double) _screenRows * _visibilityFactorY),
			SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
#elif MCHEMUL_SDL_VERSION == 3
		_window = SDL_CreateWindow (
			_screenName.c_str (),
			(int) ((double) _screenColumns * _visibilityFactorX),
			(int) ((double) _screenRows * _visibilityFactorY),
			SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN);
#endif
	}
#if MCHEMUL_SDL_VERSION == 2 && defined (_WIN32)
	else
		_window = SDL_CreateWindowFrom (nativeWindow);
#elif MCHEMUL_SDL_VERSION == 3 && defined (_WIN32)
	else
	{
		SDL_PropertiesID properties = SDL_CreateProperties ();
		if (properties != 0)
		{
			if (SDL_SetPointerProperty (properties, SDL_PROP_WINDOW_CREATE_WIN32_HWND_POINTER, nativeWindow) &&
				SDL_SetBooleanProperty (properties, SDL_PROP_WINDOW_CREATE_HIDDEN_BOOLEAN, true))
				_window = SDL_CreateWindowWithProperties (properties);
			SDL_DestroyProperties (properties);
		}
	}
#endif
	if (_window == nullptr)
	{
		_error = MCHEmul::_INIT_ERROR;
		return;
	}

#if MCHEMUL_SDL_VERSION == 3
	// A host panel manages its own size, position and DPI.
	if (nativeWindow == nullptr)
	{
		SDL_DisplayID display = SDL_GetDisplayForWindow (_window);
		float displayScale = SDL_GetWindowDisplayScale (_window);
		if (display == 0 || displayScale <= 0.0f)
		{
			_error = MCHEmul::_INIT_ERROR;

			return;
		}

		// Apply the desktop scale once, keeping the emulator's own zoom unchanged.
		double width = std::round (
			(double) _screenColumns * _visibilityFactorX * (double) displayScale);
		double height = std::round (
			(double) _screenRows * _visibilityFactorY * (double) displayScale);

		if (!std::isfinite (width) || !std::isfinite (height) ||
			width < 1.0 || height < 1.0 ||
			width > (double) std::numeric_limits <int>::max () ||
			height > (double) std::numeric_limits <int>::max ())
		{
			_error = MCHEmul::_INIT_ERROR;

			return;
		}

		if (!SDL_SetWindowSize (_window, (int) width, (int) height))
		{
			_error = MCHEmul::_INIT_ERROR;

			return;
		}

		// Center the final size on the display whose scale was used above.
		if (!SDL_SetWindowPosition (_window,
				SDL_WINDOWPOS_CENTERED_DISPLAY (display), SDL_WINDOWPOS_CENTERED_DISPLAY (display)))
		{
			_error = MCHEmul::_INIT_ERROR;

			return;
		}
	}
#endif

#if MCHEMUL_SDL_VERSION == 2
	_renderer = SDL_CreateRenderer (_window, -1, SDL_RENDERER_ACCELERATED);
#elif MCHEMUL_SDL_VERSION == 3
	_renderer = SDL_CreateRenderer (_window, nullptr);
#endif
	if (_renderer == nullptr)
	{
		_error = MCHEmul::_INIT_ERROR;
		return;
	}

	// Keep the framebuffer aspect ratio when resizing the output window.
#if MCHEMUL_SDL_VERSION == 2
	bool result = SDL_RenderSetLogicalSize (_renderer, (int) _screenColumns, (int) _screenRows) == 0 &&
		SDL_SetRenderDrawBlendMode (_renderer, SDL_BLENDMODE_BLEND) == 0;
	SDL_SetHint (SDL_HINT_RENDER_SCALE_QUALITY, "nearest");
#elif MCHEMUL_SDL_VERSION == 3
	bool result = SDL_SetRenderLogicalPresentation (_renderer,
		(int) _screenColumns, (int) _screenRows, SDL_LOGICAL_PRESENTATION_LETTERBOX) &&
		SDL_SetRenderDrawBlendMode (_renderer, SDL_BLENDMODE_BLEND);
#endif

	if (!result)
	{
		_error = MCHEmul::_INIT_ERROR;

		return;
	}

	_texture = SDL_CreateTexture (_renderer, SDL_PIXELFORMAT_ARGB8888,
		SDL_TEXTUREACCESS_STREAMING, (int) _screenColumns, (int) _screenRows);
	if (_texture == nullptr)
	{
		_error = MCHEmul::_INIT_ERROR;

		return;
	}

#if MCHEMUL_SDL_VERSION == 2
	result = SDL_SetTextureBlendMode (_texture, SDL_BLENDMODE_BLEND) == 0 &&
		SDL_SetTextureScaleMode (_texture, SDL_ScaleModeNearest) == 0;
#elif MCHEMUL_SDL_VERSION == 3
	result = SDL_SetTextureBlendMode (_texture, SDL_BLENDMODE_BLEND) &&
		SDL_SetTextureScaleMode (_texture, SDL_SCALEMODE_NEAREST);
#endif

	if (!result)
	{
		_error = MCHEmul::_INIT_ERROR;

		return;
	}

#if MCHEMUL_SDL_VERSION == 3
	if (nativeWindow == nullptr && !SDL_ShowWindow (_window))
		_error = MCHEmul::_INIT_ERROR;
#endif
}

// ---
MCHEmul::Screen::~Screen ()
{
	SDL_DestroyTexture (_texture);

	SDL_DestroyRenderer (_renderer);

	SDL_DestroyWindow (_window);
}

// ---
void MCHEmul::Screen::setCRTEffect (bool a)
{
	if (_texture == nullptr)
		return; // Construction failed; initialize will report the error.

	// Keep the last uploaded frame available when the effect is changed while paused.
#if MCHEMUL_SDL_VERSION == 2
	if (SDL_SetTextureScaleMode (_texture, a ? SDL_ScaleModeLinear : SDL_ScaleModeNearest) != 0)
#elif MCHEMUL_SDL_VERSION == 3
	if (!SDL_SetTextureScaleMode (_texture, a ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST))
#endif
	{
		_error = MCHEmul::_DEVICE_ERROR;

		return;
	}

	_CRTActive = a;
}

// ---
bool MCHEmul::Screen::takePicture (const std::string& fN) const
{
	size_t extensionPosition = fN.find_last_of (".");
	if (extensionPosition == std::string::npos)
		return (false);
	std::string ext = MCHEmul::upper (fN.substr (extensionPosition + 1));
	if (ext != "BMP" && ext != "PNG" && ext != "JPG" && ext != "JPEG")
		return (false);

#if MCHEMUL_SDL_VERSION == 2
	SDL_Surface* surface = capturePictureSDL2 (false);
#elif MCHEMUL_SDL_VERSION == 3
	SDL_Surface* surface = capturePictureSDL3 (false);
#endif
	if (surface == nullptr)
		return (false);

	bool result = false;
#if MCHEMUL_SDL_VERSION == 2
	if (ext == "BMP")
		result = SDL_SaveBMP (surface, fN.c_str ()) == 0;
	else if (ext == "PNG")
		result = IMG_SavePNG (surface, fN.c_str ()) == 0;
	else
		result = IMG_SaveJPG (surface, fN.c_str (), 95) == 0;

	SDL_FreeSurface (surface);
#elif MCHEMUL_SDL_VERSION == 3
	if (ext == "BMP")
		result = SDL_SaveBMP (surface, fN.c_str ());
	else if (ext == "PNG")
		result = IMG_SavePNG (surface, fN.c_str ());
	else
		result = IMG_SaveJPG (surface, fN.c_str (), 95);

	SDL_DestroySurface (surface);
#endif
	return (result);
}

// ---
SDL_Surface* MCHEmul::Screen::capturePicture () const
{
	if (!_framePresented)
		return (nullptr);

#if MCHEMUL_SDL_VERSION == 2
	return (capturePictureSDL2 (true));
#elif MCHEMUL_SDL_VERSION == 3
	return (capturePictureSDL3 (true));
#endif
}

// ---
void MCHEmul::Screen::linkToChips (const MCHEmul::Chips& c)
{
	for (MCHEmul::Chips::const_iterator i = c.begin (); i != c.end () && _graphicalChip == nullptr; 
		_graphicalChip = dynamic_cast <MCHEmul::GraphicalChip*> ((*i++).second));
	// If there is a screen it is mandatory to have a graphical chip attached...
	assert (_graphicalChip != nullptr);

	// The events comming from the graphical chip are observed here to update the screen...
	observe (_graphicalChip);
}

// ---
bool MCHEmul::Screen::initialize ()
{
	if (_error != MCHEmul::_NOERROR)
		return (false);

	_graphicsReady = false;

	_clock.start ();

	return (MCHEmul::IODevice::initialize ());
}

// ---
bool MCHEmul::Screen::simulate (MCHEmul::CPU* cpu)
{
	if (!MCHEmul::IODevice::simulate (cpu))
		return (false);

	if (_clock.tooQuick ())
	{
		_clock.countCycles (0);

		return (true); // The cycle was not executed, but everything went ok...
	}

	/** This is when the graphics have already been drawn,
		so they are ready to be pull out to the screen. */
	if (_graphicsReady)
	{
		if (!adaptToFrameBuffer ())
			return (false);

		// At this point the screen memory has the "computer screen" drawn
		// it is needed to move to the real screen later using the raster...
		// Additional things could be drawn on top of the "computer screen"...
		drawAdditional ();
		// That "computer screen" is then moved to the texture 
		// that will be moved into the screen eventually...
#if MCHEMUL_SDL_VERSION == 2
		bool result = SDL_UpdateTexture (_texture, nullptr,
			_graphicalChip -> screenMemory () -> frameData (),
			(int) (_graphicalChip -> screenMemory () -> columns () * sizeof (unsigned int))) == 0;
#elif MCHEMUL_SDL_VERSION == 3
		bool result = SDL_UpdateTexture (_texture, nullptr,
			_graphicalChip -> screenMemory () -> frameData (),
			(int) (_graphicalChip -> screenMemory () -> columns () * sizeof (unsigned int)));
#endif

		result = result && drawFrame (_CRTActive, 0x00);
#if MCHEMUL_SDL_VERSION == 2
		if (result)
			SDL_RenderPresent (_renderer);
#elif MCHEMUL_SDL_VERSION == 3
		result = result && SDL_RenderPresent (_renderer);
#endif

		if (!result)
		{
			_error = MCHEmul::_DEVICE_ERROR;

			return (false);
		}

		_framePresented = true;
		_graphicsReady = false;

		_clock.countCycles (1);
	}
	else
		_clock.countCycles (0);

	return (true);
}

// ---
MCHEmul::InfoStructure MCHEmul::Screen::getInfoStructure () const
{
	MCHEmul::InfoStructure result = std::move (MCHEmul::IODevice::getInfoStructure ());

	result.add ("NAME",		_screenName);
	result.add ("HERTZS",	std::to_string (_clock.realCyclesPerSecond ()));
	result.add ("COLUMNS",	std::to_string (_screenColumns));
	result.add ("ROWS",		std::to_string (_screenRows));

	return (result);
}

// ---
void MCHEmul::Screen::setPresentationFrequency (double hz)
{
	assert (hz > 0);

	if (_hertzs == hz)
		return;

	_hertzs = hz;
	_clock.setFactor (hz / (double) _clock.cyclesPerSecond ());
}

// ---
void MCHEmul::Screen::processEvent (const MCHEmul::Event& evnt, MCHEmul::Notifier* n)
{
	if (evnt.id () == MCHEmul::GraphicalChip::_GRAPHICSREADY)
		_graphicsReady = true; // To be processed in simulation...
}

// ---
bool MCHEmul::Screen::adaptToFrameBuffer ()
{
	const MCHEmul::ScreenMemory* screenMemory = _graphicalChip -> screenMemory ();
	const unsigned int columns = (unsigned int) screenMemory -> columns ();
	const unsigned int rows = (unsigned int) screenMemory -> rows ();
	if (columns == _screenColumns && rows == _screenRows)
		return (true);

	// Replace the texture only when a frame in the new geometry is ready.
	SDL_Texture* texture = SDL_CreateTexture
		(_renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING,
		 (int) columns, (int) rows);
	if (texture == nullptr)
	{
		_error = MCHEmul::_DEVICE_ERROR;
		return (false);
	}

#if MCHEMUL_SDL_VERSION == 2
	bool result = SDL_SetTextureBlendMode (texture, SDL_BLENDMODE_BLEND) == 0 &&
		SDL_SetTextureScaleMode (texture, _CRTActive ? SDL_ScaleModeLinear : SDL_ScaleModeNearest) == 0 &&
		SDL_RenderSetLogicalSize (_renderer, (int) columns, (int) rows) == 0;
#elif MCHEMUL_SDL_VERSION == 3
	bool result = SDL_SetTextureBlendMode (texture, SDL_BLENDMODE_BLEND) &&
		SDL_SetTextureScaleMode (texture, _CRTActive ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST) &&
		SDL_SetRenderLogicalPresentation (_renderer,
			(int) columns, (int) rows, SDL_LOGICAL_PRESENTATION_LETTERBOX);
#endif

	if (!result)
	{
		SDL_DestroyTexture (texture);

		_error = MCHEmul::_DEVICE_ERROR;

		return (false);
	}

	SDL_DestroyTexture (_texture);
	_texture = texture;
	_framePresented = false;
	_screenColumns = columns;
	_screenRows = rows;

	return (true);
}

// ---
bool MCHEmul::Screen::drawFrame (bool crt, unsigned char backgroundAlpha) const
{
	// Blend the partially transparent framebuffer over the CRT lines in both targets.
#if MCHEMUL_SDL_VERSION == 2
	bool result = SDL_SetRenderDrawColor (_renderer, 0x00, 0x00, 0x00, backgroundAlpha) == 0 &&
		SDL_RenderClear (_renderer) == 0;
#elif MCHEMUL_SDL_VERSION == 3
	bool result = SDL_SetRenderDrawColor (_renderer, 0x00, 0x00, 0x00, backgroundAlpha) &&
		SDL_RenderClear (_renderer);
#endif
	if (result && crt)
	{
#if MCHEMUL_SDL_VERSION == 2
		result = SDL_SetRenderDrawColor (_renderer, 0x30, 0x30, 0x30, 0xe0) == 0;
#elif MCHEMUL_SDL_VERSION == 3
		result = SDL_SetRenderDrawColor (_renderer, 0x30, 0x30, 0x30, 0xe0);
#endif
		for (int i = 0; result && i < (int) _screenRows; i += 2)
#if MCHEMUL_SDL_VERSION == 2
			result = SDL_RenderDrawLine (_renderer, 0, i, (int) _screenColumns, i) == 0;
#elif MCHEMUL_SDL_VERSION == 3
			result = SDL_RenderLine (_renderer, 0.0f, (float) i, (float) _screenColumns, (float) i);
#endif
	}

#if MCHEMUL_SDL_VERSION == 2
	return (result && SDL_RenderCopy (_renderer, _texture, nullptr, nullptr) == 0);
#elif MCHEMUL_SDL_VERSION == 3
	return (result && SDL_RenderTexture (_renderer, _texture, nullptr, nullptr));
#endif
}

#if MCHEMUL_SDL_VERSION == 2
// ---
SDL_Surface* MCHEmul::Screen::capturePictureSDL2 (bool presentation) const
{
	if (_renderer == nullptr || _texture == nullptr)
		return (nullptr);

	const int scale = presentation ? 1 : 4;
	int w, h;
	unsigned int format;
	if (SDL_QueryTexture (_texture, &format, nullptr, &w, &h) != 0 ||
		w <= 0 || h <= 0 || w > std::numeric_limits <int>::max () / scale ||
		h > std::numeric_limits <int>::max () / scale)
		return (nullptr);
	w *= scale; h *= scale;

	unsigned char r, g, b, a;
	if (SDL_GetRenderDrawColor (_renderer, &r, &g, &b, &a) != 0)
		return (nullptr);
	SDL_Texture* previousTarget = SDL_GetRenderTarget (_renderer);
	SDL_Texture* texture = SDL_CreateTexture (_renderer, format, SDL_TEXTUREACCESS_TARGET, w, h);
	if (texture == nullptr)
		return (nullptr);
	if (SDL_SetRenderTarget (_renderer, texture) != 0)
	{
		SDL_DestroyTexture (texture);

		return (nullptr);
	}

	SDL_Surface* surface = nullptr;
	bool result = drawFrame (presentation && _CRTActive, presentation ? 0xff : 0x00);
	if (result)
	{
		surface = SDL_CreateRGBSurfaceWithFormat (0, w, h, 32, format);
		result = surface != nullptr && SDL_RenderReadPixels (_renderer, nullptr,
			format, surface -> pixels, surface -> pitch) == 0;
	}

	// Restore the renderer before releasing the temporary target, even after capture failure.
	if (SDL_SetRenderTarget (_renderer, previousTarget) != 0)
		result = false;
	if (SDL_SetRenderDrawColor (_renderer, r, g, b, a) != 0)
		result = false;
	SDL_DestroyTexture (texture);
	if (!result && surface != nullptr)
	{
		SDL_FreeSurface (surface);
		surface = nullptr;
	}

	return (surface);
}
#elif MCHEMUL_SDL_VERSION == 3
// ---
SDL_Surface* MCHEmul::Screen::capturePictureSDL3 (bool presentation) const
{
	if (_renderer == nullptr || _texture == nullptr)
		return (nullptr);

	const int scale = presentation ? 1 : 4;
	float width, height;
	if (!SDL_GetTextureSize (_texture, &width, &height) ||
		width <= 0.0f || height <= 0.0f ||
		(double) width > (double) (std::numeric_limits <int>::max () / scale) ||
		(double) height > (double) (std::numeric_limits <int>::max () / scale))
		return (nullptr);
	int w = (int) width * scale, h = (int) height * scale;
	SDL_PropertiesID properties = SDL_GetTextureProperties (_texture);
	if (properties == 0)
		return (nullptr);
	SDL_PixelFormat format = static_cast <SDL_PixelFormat>
		(SDL_GetNumberProperty (properties, SDL_PROP_TEXTURE_FORMAT_NUMBER, SDL_PIXELFORMAT_UNKNOWN));
	if (format == SDL_PIXELFORMAT_UNKNOWN)
		return (nullptr);

	unsigned char r, g, b, a;
	if (!SDL_GetRenderDrawColor (_renderer, &r, &g, &b, &a))
		return (nullptr);
	SDL_Texture* previousTarget = SDL_GetRenderTarget (_renderer);
	SDL_Texture* texture = SDL_CreateTexture (_renderer, format, SDL_TEXTUREACCESS_TARGET, w, h);
	if (texture == nullptr)
		return (nullptr);
	if (!SDL_SetRenderTarget (_renderer, texture))
	{
		SDL_DestroyTexture (texture);

		return (nullptr);
	}

	// The temporary target matches the frame proportions, so it needs no letterboxing.
	SDL_Surface* surface = nullptr;
	bool result = SDL_SetRenderLogicalPresentation (_renderer, w, h, SDL_LOGICAL_PRESENTATION_DISABLED) &&
		drawFrame (presentation && _CRTActive, presentation ? 0xff : 0x00);
	if (result)
	{
		surface = SDL_RenderReadPixels (_renderer, nullptr);
		if (presentation && surface != nullptr && surface -> format != SDL_PIXELFORMAT_ARGB8888)
		{
			SDL_Surface* converted = SDL_ConvertSurface (surface, SDL_PIXELFORMAT_ARGB8888);
			SDL_DestroySurface (surface);
			surface = converted;
		}

		result = surface != nullptr;
	}

	// Restore the renderer before releasing the temporary target, even after capture failure.
	if (!SDL_SetRenderTarget (_renderer, previousTarget))
		result = false;
	if (!SDL_SetRenderDrawColor (_renderer, r, g, b, a))
		result = false;
	SDL_DestroyTexture (texture);
	if (!result && surface != nullptr)
	{
		SDL_DestroySurface (surface);
		surface = nullptr;
	}

	return (surface);
}
#endif
