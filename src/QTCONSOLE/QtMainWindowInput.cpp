#include <QTCONSOLE/QtMainWindow.hpp>
#include <QtCore/QEvent>
#include <QtCore/QOperatingSystemVersion>
#include <QtCore/QScopedValueRollback>
#include <QtCore/QtGlobal>
#include <QtCore/qt_windows.h>
#include <QtGui/QKeyEvent>
#include <QtGui/QMouseEvent>
#include <QtWidgets/QApplication>
#include <map>

thread_local bool MCHEmul::QtMainWindow::_pushingPanelInput = false;

// ---
bool MCHEmul::QtMainWindow::eventFilter (QObject* object, QEvent* evnt)
{
	if (object != _screenPanel || _inputScreen == nullptr)
		return (QMainWindow::eventFilter (object, evnt));

	switch (evnt -> type ())
	{
		case QEvent::ShortcutOverride:
		case QEvent::KeyPress:
		case QEvent::KeyRelease:
			if (routeKey (*static_cast <QKeyEvent*> (evnt)))
			{
				evnt -> accept ();

				return (true);
			}
			break;

		case QEvent::MouseMove:
		case QEvent::MouseButtonPress:
		case QEvent::MouseButtonRelease:
		case QEvent::MouseButtonDblClick:
			return (routeMouse (*static_cast <QMouseEvent*> (evnt)));

		case QEvent::FocusOut:
			releasePanelInput ();
			break;

		case QEvent::Leave:
			if (acceptsEmulatedMouse ())
				pushMouse (true, false, -1.0f, -1.0f);
			break;

		default:
			break;
	}

	return (QMainWindow::eventFilter (object, evnt));
}

// ---
#if QT_VERSION >= QT_VERSION_CHECK (6, 0, 0)
bool MCHEmul::QtMainWindow::nativeEventFilter
	(const QByteArray& eventType, void* message, qintptr* result)
#else
bool MCHEmul::QtMainWindow::nativeEventFilter
	(const QByteArray& eventType, void* message, long* result)
#endif
{
	if (_inputScreen == nullptr || eventType != "windows_generic_MSG")
		return (false);

	const MSG* msg = static_cast <const MSG*> (message);
	if (msg -> message != WM_KEYDOWN && msg -> message != WM_KEYUP &&
		msg -> message != WM_SYSKEYUP)
		return (false);

	// Menus, dialogs and other widgets retain their normal keyboard input.
	if (!_screenPanel -> hasFocus () || !isActiveWindow () ||
		QApplication::activePopupWidget () != nullptr ||
		QApplication::activeModalWidget () != nullptr)
		return (false);

	// Bits 16-23 hold the scan code and bit 24 marks an extended key.
	const unsigned int scancode = (unsigned int) ((msg -> lParam >> 16) & 0x1ff);
	const SDL_Scancode key = windowsScancode (scancode);
	if (key == SDL_SCANCODE_UNKNOWN)
		return (false);

	const bool intercepted = _nativeDeadKeys.find (key) != _nativeDeadKeys.end ();
	if (msg -> message != WM_KEYDOWN)
	{
		// The modifiers may have changed since the physical press.
		if (!intercepted)
			return (false);

		if (pushKey (key, false))
		{
			_pressedKeys.erase (key);
			_nativeDeadKeys.erase (key);
		}
	}
	else if (!intercepted)
	{
		if ((msg -> lParam & 0x40000000) != 0 ||
			_pressedKeys.find (key) != _pressedKeys.end ())
			return (false);

		// Windows 10 1607 introduced the non-mutating ToUnicodeEx flag.
		static const QOperatingSystemVersion minVersion
			(QOperatingSystemVersion::Windows, 10, 0, 14393);
		if (QOperatingSystemVersion::current () < minVersion)
			return (false);

		BYTE state [256];
		if (!GetKeyboardState (state))
			return (false);

		// Leave system shortcuts and AltGr combinations to Qt.
		if ((state [VK_CONTROL] & 0x80) != 0 || (state [VK_MENU] & 0x80) != 0)
			return (false);

		WCHAR text [8];
		// Bit 2 preserves the composition state while checking for a dead key.
		if (ToUnicodeEx ((UINT) msg -> wParam, scancode & 0xff,
			state, text, 8, 0x04, GetKeyboardLayout (0)) >= 0)
			return (false);

		if (!acceptsEmulatedKey (key) || !pushKey (key, true))
			return (false);

		_pressedKeys.insert (key);
		_nativeDeadKeys.insert (key);
	}

	// Consume the press, its repeats and the release before TranslateMessage.
	if (result != nullptr)
		*result = 0;

	return (true);
}

// ---
bool MCHEmul::QtMainWindow::routeKey (const QKeyEvent& evnt)
{
	const SDL_Scancode key = windowsScancode (evnt.nativeScanCode ());
	const bool held = _pressedKeys.find (key) != _pressedKeys.end ();

	if (evnt.type () == QEvent::KeyRelease)
	{
		if (!held)
			return (false);

		if (!evnt.isAutoRepeat () && pushKey (key, false))
		{
			_pressedKeys.erase (key);
			_nativeDeadKeys.erase (key);
		}

		return (true);
	}

	// Leave the window shortcuts and menu mnemonics available to Qt.
	if (evnt.modifiers ().testFlag (Qt::AltModifier) &&
		(evnt.key () == Qt::Key_F || evnt.key () == Qt::Key_C ||
		 evnt.key () == Qt::Key_H || evnt.key () == Qt::Key_F4))
		return (false);

	if (!acceptsEmulatedKey (key))
		return (false);

	// Claim the shortcut during Qt's preliminary event. The following KeyPress
	// queues the SDL event, once for each physical press.
	if (evnt.type () == QEvent::ShortcutOverride || held)
		return (true);

	if (evnt.isAutoRepeat () || !pushKey (key, true))
		return (false);

	_pressedKeys.insert (key);

	return (true);
}

// ---
bool MCHEmul::QtMainWindow::routeMouse (const QMouseEvent& evnt)
{
	const bool movement = evnt.type () == QEvent::MouseMove;
	if (!acceptsEmulatedMouse () || (!movement && evnt.button () != Qt::LeftButton))
		return (false);

	float x = -1.0f, y = -1.0f;
	const bool inside = mouseWindowPosition (evnt, x, y);

	if (movement)
	{
		if (inside)
			return (pushMouse (true, false, x, y));

		pushMouse (true, false, -1.0f, -1.0f);

		return (false);
	}

	if (evnt.type () == QEvent::MouseButtonRelease)
	{
		if (!_leftButtonPressed)
			return (false);

		if (pushMouse (false, false, x, y))
			_leftButtonPressed = false;

		return (true);
	}

	if (_leftButtonPressed)
		return (true);

	// The emulated pointing device needs the new position when it sees the press.
	if (!inside || !pushMouse (true, false, x, y) ||
		!pushMouse (false, true, x, y))
		return (false);

	_leftButtonPressed = true;

	return (true);
}

// ---
bool MCHEmul::QtMainWindow::mouseWindowPosition
	(const QMouseEvent& evnt, float& x, float& y) const
{
#if QT_VERSION >= QT_VERSION_CHECK (6, 0, 0)
	const QPointF position = evnt.position ();
#else
	const QPointF position = evnt.localPos ();
#endif

	const int panelWidth = _screenPanel -> width (), panelHeight = _screenPanel -> height ();
	if (position.x () < 0.0 || position.y () < 0.0 ||
		position.x () >= panelWidth || position.y () >= panelHeight)
		return (false);

	SDL_Window* window = SDL_GetWindowFromID (_inputScreen -> sdlWindowId ());
	if (window == nullptr)
		return (false);

	SDL_Renderer* renderer = SDL_GetRenderer (window);
	if (renderer == nullptr)
		return (false);

	int windowWidth = 0, windowHeight = 0;
#if MCHEMUL_SDL_VERSION == 2
	SDL_GetWindowSize (window, &windowWidth, &windowHeight);
#elif MCHEMUL_SDL_VERSION == 3
	if (!SDL_GetWindowSize (window, &windowWidth, &windowHeight))
		return (false);
#endif
	if (windowWidth <= 0 || windowHeight <= 0)
		return (false);

	// Convert Qt's panel coordinates to SDL window units before testing the viewport.
	const float windowX = (float) (position.x () * windowWidth / panelWidth);
	const float windowY = (float) (position.y () * windowHeight / panelHeight);
	float logicalX = 0.0f, logicalY = 0.0f;
#if MCHEMUL_SDL_VERSION == 2
	SDL_RenderWindowToLogical (renderer, (int) windowX, (int) windowY, &logicalX, &logicalY);
#elif MCHEMUL_SDL_VERSION == 3
	if (!SDL_RenderCoordinatesFromWindow (renderer, windowX, windowY, &logicalX, &logicalY))
		return (false);
#endif

	// The logical viewport excludes the bars around the image. Keep the event in
	// window units so the SDL input path can perform its own screen conversion.
	if (logicalX < 0.0f || logicalY < 0.0f ||
		logicalX >= _inputScreen -> screenColumns () ||
		logicalY >= _inputScreen -> screenRows ())
		return (false);

	x = windowX;
	y = windowY;

	return (true);
}

// ---
bool MCHEmul::QtMainWindow::pushKey (SDL_Scancode key, bool pressed) const
{
	SDL_Event evnt = { };
	evnt.key.windowID = _inputScreen -> sdlWindowId ();
#if MCHEMUL_SDL_VERSION == 2
	evnt.type = pressed ? SDL_KEYDOWN : SDL_KEYUP;
	evnt.key.keysym.scancode = key;
	evnt.key.state = pressed ? SDL_PRESSED : SDL_RELEASED;
#elif MCHEMUL_SDL_VERSION == 3
	evnt.type = pressed ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
	evnt.key.scancode = key;
	evnt.key.down = pressed;
#endif

	return (pushSDLEvent (evnt));
}

// ---
bool MCHEmul::QtMainWindow::pushMouse
	(bool movement, bool pressed, float x, float y) const
{
	// An off-screen sentinel bypasses coordinate conversion in both SDL versions.
	const unsigned int windowId = x < 0.0f ? 0u : _inputScreen -> sdlWindowId ();
	SDL_Event evnt = { };

	if (movement)
	{
		evnt.motion.windowID = windowId;
#if MCHEMUL_SDL_VERSION == 2
		evnt.type = SDL_MOUSEMOTION;
		evnt.motion.x = (int) x;
		evnt.motion.y = (int) y;
#elif MCHEMUL_SDL_VERSION == 3
		evnt.type = SDL_EVENT_MOUSE_MOTION;
		evnt.motion.x = x;
		evnt.motion.y = y;
#endif
	}
	else
	{
		evnt.button.windowID = windowId;
		evnt.button.button = SDL_BUTTON_LEFT;
#if MCHEMUL_SDL_VERSION == 2
		evnt.type = pressed ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
		evnt.button.state = pressed ? SDL_PRESSED : SDL_RELEASED;
		evnt.button.x = (int) x;
		evnt.button.y = (int) y;
#elif MCHEMUL_SDL_VERSION == 3
		evnt.type = pressed ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
		evnt.button.down = pressed;
		evnt.button.x = x;
		evnt.button.y = y;
#endif
	}

	return (pushSDLEvent (evnt));
}

// ---
void MCHEmul::QtMainWindow::releasePanelInput ()
{
	// Once Qt moves focus to a menu or dialog, the panel may miss the physical releases.
	for (auto i = _pressedKeys.begin (); i != _pressedKeys.end ();)
		if (pushKey (*i, false))
		{
			_nativeDeadKeys.erase (*i);
			i = _pressedKeys.erase (i);
		}
		else
			++i;

	if (_leftButtonPressed && pushMouse (false, false, -1.0f, -1.0f))
		_leftButtonPressed = false;

	if (acceptsEmulatedMouse ())
		pushMouse (true, false, -1.0f, -1.0f);
}

// ---
SDL_Scancode MCHEmul::QtMainWindow::windowsScancode (unsigned int scancode)
{
	// Use Windows scan codes so host text layout and modifiers leave key positions intact.
	static const std::map <unsigned int, SDL_Scancode> keys =
	{
		{ 0x01, SDL_SCANCODE_ESCAPE },
		{ 0x02, SDL_SCANCODE_1 },
		{ 0x03, SDL_SCANCODE_2 },
		{ 0x04, SDL_SCANCODE_3 },
		{ 0x05, SDL_SCANCODE_4 },
		{ 0x06, SDL_SCANCODE_5 },
		{ 0x07, SDL_SCANCODE_6 },
		{ 0x08, SDL_SCANCODE_7 },
		{ 0x09, SDL_SCANCODE_8 },
		{ 0x0a, SDL_SCANCODE_9 },
		{ 0x0b, SDL_SCANCODE_0 },
		{ 0x0c, SDL_SCANCODE_MINUS },
		{ 0x0d, SDL_SCANCODE_EQUALS },
		{ 0x0e, SDL_SCANCODE_BACKSPACE },
		{ 0x0f, SDL_SCANCODE_TAB },
		{ 0x10, SDL_SCANCODE_Q },
		{ 0x11, SDL_SCANCODE_W },
		{ 0x12, SDL_SCANCODE_E },
		{ 0x13, SDL_SCANCODE_R },
		{ 0x14, SDL_SCANCODE_T },
		{ 0x15, SDL_SCANCODE_Y },
		{ 0x16, SDL_SCANCODE_U },
		{ 0x17, SDL_SCANCODE_I },
		{ 0x18, SDL_SCANCODE_O },
		{ 0x19, SDL_SCANCODE_P },
		{ 0x1a, SDL_SCANCODE_LEFTBRACKET },
		{ 0x1b, SDL_SCANCODE_RIGHTBRACKET },
		{ 0x1c, SDL_SCANCODE_RETURN },
		{ 0x1d, SDL_SCANCODE_LCTRL },
		{ 0x1e, SDL_SCANCODE_A },
		{ 0x1f, SDL_SCANCODE_S },
		{ 0x20, SDL_SCANCODE_D },
		{ 0x21, SDL_SCANCODE_F },
		{ 0x22, SDL_SCANCODE_G },
		{ 0x23, SDL_SCANCODE_H },
		{ 0x24, SDL_SCANCODE_J },
		{ 0x25, SDL_SCANCODE_K },
		{ 0x26, SDL_SCANCODE_L },
		{ 0x27, SDL_SCANCODE_SEMICOLON },
		{ 0x28, SDL_SCANCODE_APOSTROPHE },
		{ 0x29, SDL_SCANCODE_GRAVE },
		{ 0x2a, SDL_SCANCODE_LSHIFT },
		{ 0x2b, SDL_SCANCODE_BACKSLASH },
		{ 0x2c, SDL_SCANCODE_Z },
		{ 0x2d, SDL_SCANCODE_X },
		{ 0x2e, SDL_SCANCODE_C },
		{ 0x2f, SDL_SCANCODE_V },
		{ 0x30, SDL_SCANCODE_B },
		{ 0x31, SDL_SCANCODE_N },
		{ 0x32, SDL_SCANCODE_M },
		{ 0x33, SDL_SCANCODE_COMMA },
		{ 0x34, SDL_SCANCODE_PERIOD },
		{ 0x35, SDL_SCANCODE_SLASH },
		{ 0x36, SDL_SCANCODE_RSHIFT },
		{ 0x37, SDL_SCANCODE_KP_MULTIPLY },
		{ 0x38, SDL_SCANCODE_LALT },
		{ 0x39, SDL_SCANCODE_SPACE },
		{ 0x3a, SDL_SCANCODE_CAPSLOCK },
		{ 0x3b, SDL_SCANCODE_F1 },
		{ 0x3c, SDL_SCANCODE_F2 },
		{ 0x3d, SDL_SCANCODE_F3 },
		{ 0x3e, SDL_SCANCODE_F4 },
		{ 0x3f, SDL_SCANCODE_F5 },
		{ 0x40, SDL_SCANCODE_F6 },
		{ 0x41, SDL_SCANCODE_F7 },
		{ 0x42, SDL_SCANCODE_F8 },
		{ 0x47, SDL_SCANCODE_KP_7 },
		{ 0x48, SDL_SCANCODE_KP_8 },
		{ 0x49, SDL_SCANCODE_KP_9 },
		{ 0x4a, SDL_SCANCODE_KP_MINUS },
		{ 0x4b, SDL_SCANCODE_KP_4 },
		{ 0x4c, SDL_SCANCODE_KP_5 },
		{ 0x4d, SDL_SCANCODE_KP_6 },
		{ 0x4e, SDL_SCANCODE_KP_PLUS },
		{ 0x4f, SDL_SCANCODE_KP_1 },
		{ 0x50, SDL_SCANCODE_KP_2 },
		{ 0x51, SDL_SCANCODE_KP_3 },
		{ 0x52, SDL_SCANCODE_KP_0 },
		{ 0x53, SDL_SCANCODE_KP_PERIOD },
		{ 0x58, SDL_SCANCODE_F12 },
		{ 0x7e, SDL_SCANCODE_KP_COMMA },
		{ 0x11c, SDL_SCANCODE_KP_ENTER },
		{ 0x11d, SDL_SCANCODE_RCTRL },
		{ 0x135, SDL_SCANCODE_KP_DIVIDE },
		{ 0x147, SDL_SCANCODE_HOME },
		{ 0x148, SDL_SCANCODE_UP },
		{ 0x149, SDL_SCANCODE_PAGEUP },
		{ 0x14b, SDL_SCANCODE_LEFT },
		{ 0x14d, SDL_SCANCODE_RIGHT },
		{ 0x14f, SDL_SCANCODE_END },
		{ 0x150, SDL_SCANCODE_DOWN },
		{ 0x151, SDL_SCANCODE_PAGEDOWN },
		{ 0x152, SDL_SCANCODE_INSERT },
		{ 0x153, SDL_SCANCODE_DELETE }
	};

	const auto i = keys.find (scancode);
	return ((i == keys.end ()) ? SDL_SCANCODE_UNKNOWN : (*i).second);
}

// ---
bool MCHEmul::QtMainWindow::pushSDLEvent (SDL_Event& evnt)
{
	const QScopedValueRollback <bool> forwarding (_pushingPanelInput, true);
#if MCHEMUL_SDL_VERSION == 2
	return (SDL_PushEvent (&evnt) == 1);
#elif MCHEMUL_SDL_VERSION == 3
	return (SDL_PushEvent (&evnt));
#endif
}

// ---
// Accept keyboard and mouse button/motion events forwarded by the panel.
// Keep other SDL events on their native path, including controller events.
#if MCHEMUL_SDL_VERSION == 2
int SDLCALL MCHEmul::QtMainWindow::filterNativeInput (void*, SDL_Event* evnt)
{
	switch (evnt -> type)
	{
		case SDL_KEYDOWN:
		case SDL_KEYUP:
		case SDL_MOUSEMOTION:
		case SDL_MOUSEBUTTONDOWN:
		case SDL_MOUSEBUTTONUP:
			return (_pushingPanelInput ? 1 : 0);

		default:
			return (1);
	}
}
#elif MCHEMUL_SDL_VERSION == 3
bool SDLCALL MCHEmul::QtMainWindow::filterNativeInput (void*, SDL_Event* evnt)
{
	switch (evnt -> type)
	{
		case SDL_EVENT_KEY_DOWN:
		case SDL_EVENT_KEY_UP:
		case SDL_EVENT_MOUSE_MOTION:
		case SDL_EVENT_MOUSE_BUTTON_DOWN:
		case SDL_EVENT_MOUSE_BUTTON_UP:
			return (_pushingPanelInput);

		default:
			return (true);
	}
}
#endif
