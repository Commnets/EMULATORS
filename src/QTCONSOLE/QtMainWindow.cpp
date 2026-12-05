#include <QTCONSOLE/QtMainWindow.hpp>
#include <CORE/Computer.hpp>
#include <CORE/Screen.hpp>
#include <EMULATORS/Emulator.hpp>
#include <QAction>
#include <QtCore/QCoreApplication>
#include <QtCore/QEvent>
#include <QtCore/QScopedValueRollback>
#include <QtCore/QSize>
#include <QtCore/QTimer>
#include <QtCore/QtGlobal>
#include <QtCore/qt_windows.h>
#include <QtGui/QKeyEvent>
#include <QtGui/QMouseEvent>
#include <QtGui/QScreen>
#include <QtGui/QWindow>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLayout>
#include <QtWidgets/QMenu>
#include <QtWidgets/QMenuBar>
#include <QtWidgets/QStatusBar>
#include <chrono>
#include <map>
#include <numeric>

thread_local bool MCHEmul::QtMainWindow::_pushingPanelInput = false;

// ---
MCHEmul::QtMainWindow::QtMainWindow (const QString& title)
	: QMainWindow (),
	  _screenPanel (new QWidget (this)),
	  _performanceLabel (new QLabel (tr ("-- FPS | CPU -- %"))),
	  _runAction (nullptr),
	  _stopAction (nullptr),
	  _inputMenu (nullptr),
	  _audioMenu (nullptr),
	  _debugMenu (nullptr),
	  _emulationTimer (new QTimer (this)),
	  _emulator (nullptr),
	  _inputScreen (nullptr),
	  _pressedKeys (),
	  _leftButtonPressed (false)
{
	setWindowTitle (title);

	setCentralWidget (_screenPanel);
	_screenPanel -> setAttribute (Qt::WA_NoSystemBackground);
	_screenPanel -> setAttribute (Qt::WA_OpaquePaintEvent);
	_screenPanel -> setFocusPolicy (Qt::StrongFocus);
	_screenPanel -> setMouseTracking (true);
	_screenPanel -> installEventFilter (this);

	createMenus ();

	QStatusBar* bar = statusBar ();
	bar -> setStyleSheet (QStringLiteral ("QStatusBar::item { border: none; }"));
	bar -> addPermanentWidget (_performanceLabel);

	// Refresh the display at the same scale as the core's speed measurements.
	QTimer* performanceTimer = new QTimer (this);
	performanceTimer -> setTimerType (Qt::CoarseTimer);
	connect (performanceTimer, &QTimer::timeout,
		this, &QtMainWindow::updatePerformanceStatus);
	performanceTimer -> start (1000);

	_emulationTimer -> setInterval (1);
	_emulationTimer -> setTimerType (Qt::PreciseTimer);
	connect (_emulationTimer, &QTimer::timeout, this, &QtMainWindow::runEmulationSlice);
}

// ---
void* MCHEmul::QtMainWindow::screenWindow ()
{
	return (reinterpret_cast <void*> (_screenPanel -> winId ()));
}

// ---
void MCHEmul::QtMainWindow::setEmulator (MCHEmul::Emulator* emulator)
{
	_emulationTimer -> stop ();
	if (_inputScreen != nullptr)
		SDL_SetEventFilter (nullptr, nullptr);

	_emulator = emulator;
	_inputScreen = _emulator == nullptr ? nullptr : _emulator -> computer () -> screen ();
	_pressedKeys.clear ();
	_leftButtonPressed = false;

	if (_inputScreen != nullptr)
	{
		SDL_SetEventFilter (&QtMainWindow::filterNativeInput, nullptr);
		_screenPanel -> setFocus (Qt::OtherFocusReason);
	}

	updateControlActions ();
}

// ---
void MCHEmul::QtMainWindow::startEmulation ()
{
	// Qt needs to lay out the native window before the panel is sized.
	MCHEmul::Emulator* emulator = _emulator;
	if (emulator == nullptr)
		return;

	QTimer::singleShot (0, this, [this, emulator] ()
		{
			if (_emulator != emulator || _emulationTimer -> isActive ())
				return;

			if (_inputScreen != nullptr)
				sizeForScreen (*_inputScreen);

			emulator -> computer () -> startsSpeedClock ();
			_emulationTimer -> start ();
		});
}

// ---
const MCHEmul::Computer* MCHEmul::QtMainWindow::computer () const
{
	return (_emulator == nullptr ? nullptr : _emulator -> computer ());
}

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
void MCHEmul::QtMainWindow::createMenus ()
{
	QMenu* file = menuBar () -> addMenu (tr ("&File"));
	addPendingAction (*file, tr ("Connect..."), this, &QtMainWindow::connectPeripheral);
	addPendingAction (*file, tr ("Load..."), this, &QtMainWindow::loadFile);
	addPendingAction (*file, tr ("Save As..."), this, &QtMainWindow::saveFileAs);
	file -> addSeparator ();
	addPendingAction (*file, tr ("Exit"), this, &QtMainWindow::exitApplication);

	QMenu* control = menuBar () -> addMenu (tr ("&Control"));
	_runAction = control -> addAction (tr ("Run"));
	_stopAction = control -> addAction (tr ("Stop"));
	connect (_runAction, &QAction::triggered, this, &QtMainWindow::runEmulation);
	connect (_stopAction, &QAction::triggered, this, &QtMainWindow::stopEmulation);
	control -> addSeparator ();
	addPendingAction (*control, tr ("Step Instruction"), this, &QtMainWindow::stepInstruction);
	addPendingAction (*control, tr ("Step Until Stack..."), this, &QtMainWindow::stepUntilStack);
	control -> addSeparator ();
	addPendingAction (*control, tr ("Restart..."), this, &QtMainWindow::restartEmulation);
	addPendingAction (*control, tr ("Speed..."), this, &QtMainWindow::showSpeedSettings);
	updateControlActions ();

	QMenu* devices = menuBar () -> addMenu (tr ("Devices"));
	QMenu* connectedDevices = devices -> addMenu (tr ("Connected Devices"));
	addPendingAction (*connectedDevices, tr ("Inspect..."), this, &QtMainWindow::showConnectedDevices);
	addPendingAction (*connectedDevices, tr ("Disconnect..."), this, &QtMainWindow::disconnectPeripheral);
	devices -> addSeparator ();
	addPendingAction (*devices, tr ("Disk Drives..."), this, &QtMainWindow::showDiskDrives);
	addPendingAction (*devices, tr ("Datasette..."), this, &QtMainWindow::showDatasette);
	addPendingAction (*devices, tr ("Cartridge..."), this, &QtMainWindow::showCartridge);
	addPendingAction (*devices, tr ("Printers..."), this, &QtMainWindow::showPrinters);

	_inputMenu = devices -> addMenu (tr ("Input"));
	addPendingAction (*_inputMenu, tr ("Assign Joystick..."), this, &QtMainWindow::assignJoystick);

	_audioMenu = devices -> addMenu (tr ("Audio"));
	addPendingAction (*_audioMenu, tr ("Sound"), this, &QtMainWindow::toggleSound);

	QMenu* view = menuBar () -> addMenu (tr ("View"));
	addPendingAction (*view, tr ("CRT Effect"), this, &QtMainWindow::toggleCRTEffect);
	addPendingAction (*view, tr ("Grid..."), this, &QtMainWindow::configureGrid);
	view -> addSeparator ();
	addPendingAction (*view, tr ("Save Screenshot..."), this, &QtMainWindow::saveScreenshot);

	_debugMenu = menuBar () -> addMenu (tr ("Debug"));
	QMenu* cpu = _debugMenu -> addMenu (tr ("CPU"));
	addPendingAction (*cpu, tr ("Inspect..."), this, &QtMainWindow::showCPUInspector);
	addPendingAction (*cpu, tr ("Edit Register..."), this, &QtMainWindow::editCPURegister);
	addPendingAction (*cpu, tr ("Set Program Counter..."), this, &QtMainWindow::setProgramCounter);

	QMenu* memory = _debugMenu -> addMenu (tr ("Memory"));
	addPendingAction (*memory, tr ("Inspect..."), this, &QtMainWindow::showMemoryInspector);
	addPendingAction (*memory, tr ("Decompile..."), this, &QtMainWindow::decompileMemory);
	addPendingAction (*memory, tr ("Memory Analysis..."), this, &QtMainWindow::analyzeMemory);

	addPendingAction (*_debugMenu, tr ("Breakpoints..."), this, &QtMainWindow::showBreakpoints);
	_debugMenu -> addSeparator ();
	addPendingAction (*_debugMenu, tr ("Chips..."), this, &QtMainWindow::showChipInspector);
	addPendingAction (*_debugMenu, tr ("Graphics..."), this, &QtMainWindow::showGraphicsInspector);
	addPendingAction (*_debugMenu, tr ("Interrupts..."), this, &QtMainWindow::showInterrupts);
	_debugMenu -> addSeparator ();
	addPendingAction (*_debugMenu, tr ("Trace..."), this, &QtMainWindow::showTraceSettings);
	addPendingAction (*_debugMenu, tr ("Hooks..."), this, &QtMainWindow::showHooks);

	QMenu* help = menuBar () -> addMenu (tr ("&Help"));
	addPendingAction (*help, tr ("User Guide"), this, &QtMainWindow::openUserGuide);
	addPendingAction (*help, tr ("Command Reference"), this, &QtMainWindow::showCommandReference);
	help -> addSeparator ();
	addPendingAction (*help, tr ("About"), this, &QtMainWindow::showAbout);
}

// ---
void MCHEmul::QtMainWindow::sizeForScreen (const MCHEmul::Screen& screen)
{
	layout () -> activate ();

	const int columns = (int) screen.screenColumns (), rows = (int) screen.screenRows ();
	const QSize preferred (
		qRound (columns * screen.visibilityFactorX ()),
		qRound (rows * screen.visibilityFactorY ()));

	// Measure the bars and the native frame after Windows has shown the window.
	const QSize bars = size () - _screenPanel -> size ();
	const QSize frame = frameGeometry ().size () - size ();
	const QWindow* host = windowHandle ();
	const QSize available = host -> screen () -> availableGeometry ().size () - bars - frame;
	if (available.isEmpty ())
		return;

	const QSize limit = preferred.boundedTo (available);
	const qreal ratio = host -> devicePixelRatio ();
	const int divisor = std::gcd (columns, rows);
	const int widthUnit = columns / divisor, heightUnit = rows / divisor;
	const int maximumScale = qMin (qRound (limit.width () * ratio) / widthUnit,
		qRound (limit.height () * ratio) / heightUnit);
	const HWND panelWindow = reinterpret_cast <HWND> (_screenPanel -> winId ());

	// Qt sizes widgets in logical units. Verify the resulting native client area
	// because rounding under fractional DPI can affect the two axes differently.
	for (int scale = maximumScale; scale > 0; --scale)
	{
		const int width = scale * widthUnit, height = scale * heightUnit;
		const QSize panel (qRound (width / ratio), qRound (height / ratio));
		if (panel.isEmpty () || panel.width () > limit.width () || panel.height () > limit.height ())
			continue;

		resize (panel + bars);
		layout () -> activate ();

		RECT client = { };
		if (!GetClientRect (panelWindow, &client))
			break;

		if (client.right - client.left == width && client.bottom - client.top == height)
			return;
	}

	// Keep the full image if the work area or window constraints rule out an exact fit.
	resize (preferred.scaled (limit, Qt::KeepAspectRatio) + bars);
}

// ---
void MCHEmul::QtMainWindow::runEmulationSlice ()
{
	MCHEmul::Computer* computer = _emulator -> computer ();
	const auto deadline = std::chrono::steady_clock::now () + std::chrono::milliseconds (2);
	do
	{
		// Check the host clock between batches to avoid measuring time on every cycle.
		for (unsigned int i = 0; i < 32; i++)
			if (!_emulator -> runCycle () || computer -> exit ())
			{
				_emulationTimer -> stop ();
				QCoreApplication::exit (computer -> error () == MCHEmul::_NOERROR ? 0 : 1);

				return;
			}
	}
	while (std::chrono::steady_clock::now () < deadline);

	updateControlActions ();
}

// ---
void MCHEmul::QtMainWindow::runEmulation ()
{
	if (_emulator != nullptr)
		_emulator -> computer () -> setActionForNextCycle (MCHEmul::Computer::_ACTIONCONTINUE);
}

// ---
void MCHEmul::QtMainWindow::stopEmulation ()
{
	if (_emulator != nullptr)
		_emulator -> computer () -> setActionForNextCycle (MCHEmul::Computer::_ACTIONSTOP);
}

// ---
void MCHEmul::QtMainWindow::updateControlActions ()
{
	const MCHEmul::Computer* machine = computer ();
	const bool connected = machine != nullptr;
	const bool running = connected && machine -> isRunning ();

	_runAction -> setEnabled (connected && !running);
	_stopAction -> setEnabled (running);
}

// ---
void MCHEmul::QtMainWindow::updatePerformanceStatus ()
{
	QString text = tr ("-- FPS | CPU -- %");

	const MCHEmul::Computer* machine = computer ();
	if (machine != nullptr)
	{
		if (!machine -> isRunning ())
			text = tr ("Paused");
		else
		{
			const MCHEmul::Screen* screen = machine -> screen ();
			const unsigned int cycles = machine -> realCyclesPerSecond ();

			if (screen != nullptr && cycles != 0)
			{
				const double speed = 100.0 * cycles / machine -> cyclesPerSecond ();
				text = tr ("%1 FPS | CPU %2 %")
					.arg (screen -> realHertzs ()).arg (speed, 0, 'f', 0);
			}
		}
	}

	if (_performanceLabel -> text () != text)
		_performanceLabel -> setText (text);
}

// ---
bool MCHEmul::QtMainWindow::routeKey (const QKeyEvent& evnt)
{
	const SDL_Scancode key = windowsScancode (evnt);
	const bool held = _pressedKeys.find (key) != _pressedKeys.end ();

	if (evnt.type () == QEvent::KeyRelease)
	{
		if (!held)
			return (false);

		if (!evnt.isAutoRepeat () && pushKey (key, false))
			_pressedKeys.erase (key);

		return (true);
	}

	// Leave the window shortcuts and menu mnemonics available to Qt.
	if (evnt.modifiers ().testFlag (Qt::AltModifier) &&
		(evnt.key () == Qt::Key_F || evnt.key () == Qt::Key_C ||
		 evnt.key () == Qt::Key_H || evnt.key () == Qt::Key_F4))
		return (false);

	if (!acceptsEmulatedKey (key))
		return (false);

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

	// Send the pointer position before pressing its button.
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

	const float windowX = (float) (position.x () * windowWidth / panelWidth);
	const float windowY = (float) (position.y () * windowHeight / panelHeight);
	float logicalX = 0.0f, logicalY = 0.0f;
#if MCHEMUL_SDL_VERSION == 2
	SDL_RenderWindowToLogical (renderer, (int) windowX, (int) windowY, &logicalX, &logicalY);
#elif MCHEMUL_SDL_VERSION == 3
	if (!SDL_RenderCoordinatesFromWindow (renderer, windowX, windowY, &logicalX, &logicalY))
		return (false);
#endif

	// Use logical coordinates only for hit testing. The SDL event keeps window coordinates.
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
	for (auto i = _pressedKeys.begin (); i != _pressedKeys.end ();)
		if (pushKey (*i, false))
			i = _pressedKeys.erase (i);
		else
			++i;

	if (_leftButtonPressed && pushMouse (false, false, -1.0f, -1.0f))
		_leftButtonPressed = false;

	if (acceptsEmulatedMouse ())
		pushMouse (true, false, -1.0f, -1.0f);
}

// ---
SDL_Scancode MCHEmul::QtMainWindow::windowsScancode (const QKeyEvent& evnt)
{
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
		{ 0x38, SDL_SCANCODE_LALT },
		{ 0x39, SDL_SCANCODE_SPACE },
		{ 0x3b, SDL_SCANCODE_F1 },
		{ 0x3c, SDL_SCANCODE_F2 },
		{ 0x3d, SDL_SCANCODE_F3 },
		{ 0x3e, SDL_SCANCODE_F4 },
		{ 0x3f, SDL_SCANCODE_F5 },
		{ 0x40, SDL_SCANCODE_F6 },
		{ 0x41, SDL_SCANCODE_F7 },
		{ 0x42, SDL_SCANCODE_F8 },
		{ 0x58, SDL_SCANCODE_F12 },
		{ 0x11d, SDL_SCANCODE_RCTRL },
		{ 0x147, SDL_SCANCODE_HOME },
		{ 0x148, SDL_SCANCODE_UP },
		{ 0x14b, SDL_SCANCODE_LEFT },
		{ 0x14d, SDL_SCANCODE_RIGHT },
		{ 0x150, SDL_SCANCODE_DOWN },
		{ 0x152, SDL_SCANCODE_INSERT },
		{ 0x153, SDL_SCANCODE_DELETE }
	};

	const auto i = keys.find (evnt.nativeScanCode ());
	return (i == keys.end () ? SDL_SCANCODE_UNKNOWN : (*i).second);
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
