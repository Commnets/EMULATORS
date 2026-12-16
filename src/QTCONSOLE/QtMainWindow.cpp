#include <QTCONSOLE/QtMainWindow.hpp>
#include <CORE/Computer.hpp>
#include <CORE/Screen.hpp>
#include <QAction>
#include <QtCore/QCoreApplication>
#include <QtCore/QTimer>
#include <QtWidgets/QInputDialog>
#include <QtWidgets/QLabel>
#include <QtWidgets/QStatusBar>
#include <chrono>

// ---
MCHEmul::QtMainWindow::QtMainWindow
	(const QString& title, MCHEmul::CommandBuilder* commandBuilder, const QString& userGuideFileName)
	: QMainWindow (),
	  _userGuideFileName (userGuideFileName),
	  _screenPanel (new QWidget (this)),
	  _performanceLabel (new QLabel (tr ("-- FPS | CPU -- %"))),
	  _connectAction (nullptr),
	  _loadAction (nullptr),
	  _saveAsAction (nullptr),
	  _datasetteAction (nullptr),
	  _assignJoystickAction (nullptr),
	  _runAction (nullptr),
	  _stopAction (nullptr),
	  _stepInstructionAction (nullptr),
	  _stepUntilStackAction (nullptr),
	  _softResetAction (nullptr),
	  _hardResetAction (nullptr),
	  _speedMenu (nullptr),
	  _otherSpeedAction (nullptr),
	  _soundAction (nullptr),
	  _crtEffectAction (nullptr),
	  _gridAction (nullptr),
	  _saveScreenshotAction (nullptr),
	  _debugOnAction (nullptr),
	  _debugOffAction (nullptr),
	  _debugIntOnAction (nullptr),
	  _debugIntOffAction (nullptr),
	  _queryActions (),
	  _inputMenu (nullptr),
	  _audioMenu (nullptr),
	  _helpMenu (nullptr),
	  _resultWindow (new ResultWindow (commandBuilder, *this)),
	  _emulationTimer (new QTimer (this)),
	  _emulator (nullptr),
	  _inputScreen (nullptr),
	  _peripheralSelector (),
	  _fileDialog (),
	  _datasetteWindow (),
	  _typewriterWindow (),
	  _breakpointsWindow (),
	  _hooksWindow (),
	  _printersWindow (),
	  _joystickAssignmentWindow (),
	  _pressedKeys (),
	  _nativeDeadKeys (),
	  _leftButtonPressed (false),
	  _preferredGridColor (1),
	  _customSpeedPercent (0)
{
	setWindowTitle (title);

	// SDL paints this panel directly. Giving it focus lets Qt route input from the
	// emulated screen while the rest of the window keeps the normal widget dispatch.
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

	// The footer samples the core's speed counters on their own time scale. Its
	// updates run independently of the shorter timer that drives emulation.
	QTimer* performanceTimer = new QTimer (this);
	performanceTimer -> setTimerType (Qt::CoarseTimer);
	connect (performanceTimer, &QTimer::timeout,
		this, &QtMainWindow::updatePerformanceStatus);
	connect (performanceTimer, &QTimer::timeout, this, &QtMainWindow::updateDebugActions);
	performanceTimer -> start (1000);

	_emulationTimer -> setInterval (1);
	_emulationTimer -> setTimerType (Qt::PreciseTimer);
	connect (_emulationTimer, &QTimer::timeout, this, &QtMainWindow::runEmulationSlice);
}

// ---
void MCHEmul::QtMainWindow::setEmulator (MCHEmul::Emulator* emulator)
{
	// Stop callbacks and close the dialogs before replacing their borrowed emulator.
	_emulationTimer -> stop ();
	if (_peripheralSelector != nullptr)
	{
		_peripheralSelector -> reject ();
		_peripheralSelector.clear ();
	}

	if (_fileDialog != nullptr)
	{
		_fileDialog -> reject ();
		_fileDialog.clear ();
	}

	if (_datasetteWindow != nullptr)
	{
		_datasetteWindow -> reject ();
		_datasetteWindow.clear ();
	}

	if (_typewriterWindow != nullptr)
	{
		_typewriterWindow -> reject ();
		_typewriterWindow.clear ();
	}

	if (_breakpointsWindow != nullptr)
	{
		_breakpointsWindow -> reject ();
		_breakpointsWindow.clear ();
	}

	if (_hooksWindow != nullptr)
	{
		_hooksWindow -> reject ();
		_hooksWindow.clear ();
	}

	if (_printersWindow != nullptr)
	{
		_printersWindow -> reject ();
		_printersWindow.clear ();
	}

	if (_joystickAssignmentWindow != nullptr)
	{
		_joystickAssignmentWindow -> reject ();
		_joystickAssignmentWindow.clear ();
	}

	// Remove both input filters before changing the attached screen.
	if (_inputScreen != nullptr)
	{
		QCoreApplication::instance () -> removeNativeEventFilter (this);
		SDL_SetEventFilter (nullptr, nullptr);
	}

	_emulator = emulator;
	MCHEmul::Computer* machine =
		(_emulator == nullptr) ? nullptr : _emulator -> computer ();
	_resultWindow -> setComputer (machine);
	_inputScreen =
		(machine == nullptr) ? nullptr : machine -> screen ();
	_pressedKeys.clear ();
	_nativeDeadKeys.clear ();
	_leftButtonPressed = false;

	if (_inputScreen != nullptr)
	{
		SDL_SetEventFilter (&QtMainWindow::filterNativeInput, nullptr);
		QCoreApplication::instance () -> installNativeEventFilter (this);
		_screenPanel -> setFocus (Qt::OtherFocusReason);
	}

	updateControlActions ();
	updateDeviceActions ();
	_customSpeedPercent = 0;
	updateSpeedMenu ();
	updateDebugActions ();
}

// ---
void MCHEmul::QtMainWindow::startEmulation ()
{
	// Wait for Qt to establish the native frame and monitor scale before fitting
	// the panel or starting the core's speed clock.
	MCHEmul::Emulator* emulator = _emulator;
	if (emulator == nullptr)
		return;

	QTimer::singleShot (0, this, [this, emulator] ()
		{
			// The attachment may have changed since the callback was queued.
			if (_emulator != emulator || _emulationTimer -> isActive ())
				return;

			if (_inputScreen != nullptr)
				sizeForScreen (*_inputScreen);

			emulator -> computer () -> startsSpeedClock ();
			_emulationTimer -> start ();
		});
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
void MCHEmul::QtMainWindow::stepInstruction ()
{
	if (_emulator != nullptr && !_emulator -> computer () -> isRunning ())
		_emulator -> computer () -> setActionForNextCycle (MCHEmul::Computer::_ACTIONNEXT);
}

// ---
void MCHEmul::QtMainWindow::stepUntilStack ()
{
	if (_emulator != nullptr && !_emulator -> computer () -> isRunning ())
		_emulator -> computer () -> setActionForNextCycle (MCHEmul::Computer::_ACTIONNEXTSTACK);
}

// ---
void MCHEmul::QtMainWindow::showSpeedSettings ()
{
	const MCHEmul::Computer* machine = computer ();
	if (machine == nullptr)
		return;

	// QAction changes the check before emitting triggered. Restore it until acceptance.
	updateSpeedMenu ();

	// Keep the target cycle rate within the range of the clock's counters.
	const unsigned long long maxPercent =
		100ULL * UINT_MAX / machine -> cyclesPerSecond ();
	const int maximum = (int) (qMin (maxPercent, (unsigned long long) (INT_MAX)));
	const int current = qRound (qBound (1.0, machine -> clock ().factor () * 100.0,
		(double) (maximum)));

	bool accepted = false;
	const int percent = QInputDialog::getInt (this, tr ("Emulation Speed"),
		tr ("Speed (%)"), current, 1, maximum, 1, &accepted);

	if (accepted && computer () == machine)
		setSpeedPercent (percent, true);
	else
		updateSpeedMenu ();
}

// ---
void MCHEmul::QtMainWindow::requestReset (unsigned int level)
{
	if (_emulator == nullptr)
		return;

	MCHEmul::Computer* machine = _emulator -> computer ();
	// Use the core's restart request so the timer can service it between batches.
	// Expansion-port events can request a restart through the same path.
	machine -> setNextStartStopped (false);
	machine -> setRestartAfterExit (true, level);
	machine -> setExit (true);
}

// ---
void MCHEmul::QtMainWindow::setSpeedPercent (int percent, bool custom)
{
	MCHEmul::Computer* machine = (_emulator == nullptr) ? nullptr : _emulator -> computer ();
	if (machine == nullptr)
		return;

	const double factor = percent / 100.0;
	if (machine -> clock ().factor () != factor)
		machine -> clock ().setFactor (factor);

	_customSpeedPercent = custom ? percent : 0;
	updateSpeedMenu ();
}

// ---
void MCHEmul::QtMainWindow::updateSpeedMenu ()
{
	const MCHEmul::Computer* machine = computer ();
	_speedMenu -> setEnabled (machine != nullptr);

	QAction* selected = nullptr;
	if (machine != nullptr)
	{
		const double factor = machine -> clock ().factor ();
		selected = _otherSpeedAction;

		// Keep Other checked if the user entered a percentage that matches a preset.
		if (_customSpeedPercent == 0 || !qFuzzyCompare (factor, _customSpeedPercent / 100.0))
			for (QAction* action : _speedMenu -> actions ())
				if (action -> data ().isValid () &&
					qFuzzyCompare (factor, action -> data ().toInt () / 100.0))
				{
					selected = action;

					break;
				}
	}

	for (QAction* action : _speedMenu -> actions ())
		if (action -> isCheckable ())
			action -> setChecked (action == selected);
}

// ---
void MCHEmul::QtMainWindow::runEmulationSlice ()
{
	MCHEmul::Computer* computer = _emulator -> computer ();
	// Qt schedules opportunities to run. The core accounts for CPU speed and
	// continues to service I/O when execution is paused.
	const auto deadline = std::chrono::steady_clock::now () + std::chrono::milliseconds (2);
	do
	{
		// Check the host clock between batches to avoid measuring time on every cycle.
		for (unsigned int i = 0; i < 32; i++)
			if (!_emulator -> runCycle () || computer -> exit ())
			{
				// A core restart reuses the attached emulator and its SDL panel.
				if (computer -> restartAfterExit ())
				{
					const bool restarted = computer -> restart ();
					computer -> setRestartAfterExit (false);
					if (restarted)
					{
						computer -> startsSpeedClock ();
						computer -> setActionForNextCycle (MCHEmul::Computer::_ACTIONCONTINUE);
						updateControlActions ();
						updateDeviceActions ();

						return;
					}

					_emulationTimer -> stop ();
					QCoreApplication::exit (1);

					return;
				}

				_emulationTimer -> stop ();
				QCoreApplication::exit ((computer -> error () == MCHEmul::_NOERROR) ? 0 : 1);

				return;
			}
	}
	while (std::chrono::steady_clock::now () < deadline);

	updateControlActions ();
}

// ---
void MCHEmul::QtMainWindow::updateControlActions ()
{
	const MCHEmul::Computer* machine = computer ();
	const bool connected = machine != nullptr;
	const bool running = connected && machine -> isRunning ();

	_runAction -> setEnabled (connected && !running);
	_stopAction -> setEnabled (running);
	_stepInstructionAction -> setEnabled (connected && !running);
	_stepUntilStackAction -> setEnabled (connected && !running);
	_softResetAction -> setEnabled (connected);
	_hardResetAction -> setEnabled (connected);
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
