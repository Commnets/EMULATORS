#include <QTCONSOLE/QtMainWindow.hpp>
#include <CORE/Command.hpp>
#include <CORE/Computer.hpp>
#include <CORE/FmterBuilder.hpp>
#include <CORE/Screen.hpp>
#include <CORE/Sound.hpp>
#include <EMULATORS/Emulator.hpp>
#include <QAction>
#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QEvent>
#include <QtCore/QFileInfo>
#include <QtCore/QScopedValueRollback>
#include <QtCore/QSignalBlocker>
#include <QtCore/QStringList>
#include <QtCore/QSize>
#include <QtCore/QTimer>
#include <QtCore/QUrl>
#include <QtCore/QtGlobal>
#include <QtCore/qt_windows.h>
#include <QtGui/QDesktopServices>
#include <QtGui/QFontDatabase>
#include <QtGui/QKeyEvent>
#include <QtGui/QMouseEvent>
#include <QtGui/QPixmap>
#include <QtGui/QScreen>
#include <QtGui/QWindow>
#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLayout>
#include <QtWidgets/QMenu>
#include <QtWidgets/QMenuBar>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QStatusBar>
#include <QtWidgets/QTreeWidget>
#include <chrono>
#include <map>
#include <numeric>

// Refer to the rcc initializer so the linker pulls the resources from the static library.
extern int QT_MANGLE_NAMESPACE (qInitResources_qtconsole) ();

thread_local bool MCHEmul::QtMainWindow::_pushingPanelInput = false;

// ---
MCHEmul::QtMainWindow::ResultWindow::ResultWindow (MCHEmul::CommandBuilder* commandBuilder, QWidget* parent)
	: QDialog (parent),
	  MCHEmul::CommandExecuter (0, commandBuilder),
	  _output (new QPlainTextEdit (this)),
	  _computer (nullptr),
	  _command ()
{
	setAttribute (Qt::WA_QuitOnClose, false);
	// The console formatters rely on column alignment in listings and memory dumps.
	_output -> setReadOnly (true);
	_output -> setLineWrapMode (QPlainTextEdit::NoWrap);
	_output -> setFont (QFontDatabase::systemFont (QFontDatabase::FixedFont));

	QDialogButtonBox* buttons = new QDialogButtonBox (QDialogButtonBox::Close, this);
	connect (buttons -> addButton (tr ("Refresh"), QDialogButtonBox::ActionRole),
		&QPushButton::clicked, this, &ResultWindow::refresh);
	connect (buttons, &QDialogButtonBox::rejected, this, &QDialog::close);

	QVBoxLayout* layout = new QVBoxLayout (this);
	layout -> addWidget (_output);
	layout -> addWidget (buttons);
	resize (600, 400);
}

// ---
void MCHEmul::QtMainWindow::ResultWindow::setComputer (MCHEmul::Computer* computer)
{
	_computer = computer;

	hide ();
}

// ---
void MCHEmul::QtMainWindow::ResultWindow::showQuery (const QString& title, const std::string& command)
{
	_command = command;

	setWindowTitle (title);
	refresh ();
	show ();
	raise ();
	activateWindow ();
}

// ---
void MCHEmul::QtMainWindow::ResultWindow::refresh ()
{
	if (_computer == nullptr)
	{
		_output -> setPlainText (tr ("No emulator connected."));
		return;
	}

	// Resolve the text on each refresh. The builder owns the cached command instances and updates their parameters.
	MCHEmul::Command* command = commandBuilder () -> command (_command);
	if (command != nullptr)
		executeCommandNow (command, _computer);
	else
		_output -> setPlainText (tr ("Command unavailable: %1").arg (QString::fromStdString (_command)));
}

// ---
void MCHEmul::QtMainWindow::ResultWindow::manageAnswer
	(MCHEmul::Command* command, const MCHEmul::InfoStructure& result)
{
	// Strip the internal NUL separators used by some hexadecimal fields before display.
	const std::string text = MCHEmul::removeAll0 (MCHEmul::FormatterBuilder::instance () ->
		formatter (command -> name ()) -> format (result));
	_output -> setPlainText (text.empty () ? tr ("No results.") : QString::fromStdString (text));
}

// ---
void MCHEmul::QtMainWindow::ResultWindow::manageErrorInExecution
	(MCHEmul::Command* command, const MCHEmul::InfoStructure&)
{
	_output -> setPlainText (tr ("Could not execute %1.").arg (QString::fromStdString (command -> name ())));
}

// ---
MCHEmul::QtMainWindow::PeripheralSelector::PeripheralSelector
	(MCHEmul::QtMainWindow& window, MCHEmul::Emulator& emulator)
	: QDialog (&window),
	  _window (window),
	  _emulator (emulator),
	  _peripherals (new QTreeWidget (this)),
	  _status (new QLabel (this)),
	  _rows (),
	  _initialSelection ()
{
	setWindowTitle (tr ("Connect Peripherals"));
	setAttribute (Qt::WA_DeleteOnClose);
	setAttribute (Qt::WA_QuitOnClose, false);
	_peripherals -> setHeaderLabels ({ tr ("Peripheral"), tr ("Description") });
	_peripherals -> setRootIsDecorated (false);
	_peripherals -> setAlternatingRowColors (true);
	_peripherals -> header () -> setSectionResizeMode (0, QHeaderView::ResizeToContents);
	_status -> setTextFormat (Qt::PlainText);
	_status -> setWordWrap (true);

	for (const auto& peripheral : _emulator.possiblePeripherals ())
		addPeripheral (peripheral);
	reloadFromComputer ();
	if (_rows.empty ())
		_status -> setText (tr ("No peripherals available."));

	QDialogButtonBox* buttons = new QDialogButtonBox (QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	connect (_peripherals, &QTreeWidget::itemChanged, this, &PeripheralSelector::peripheralChanged);
	connect (buttons, &QDialogButtonBox::accepted, this, &PeripheralSelector::accept);
	connect (buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	QVBoxLayout* layout = new QVBoxLayout (this);
	layout -> addWidget (_peripherals);
	layout -> addWidget (_status);
	layout -> addWidget (buttons);
	resize (660, 380);
}

// ---
void MCHEmul::QtMainWindow::PeripheralSelector::accept ()
{
	if (_window._emulator != &_emulator)
	{
		reject ();

		return;
	}

	const std::set <int> selected = selectedIds ();
	std::set <int> target = connectedIds ();
	std::vector <int> toDisconnect, toConnect;

	// Apply only the changes made in this dialog, even if a different device changed meanwhile.
	for (int id : _initialSelection)
		if (selected.count (id) == 0 && target.erase (id) != 0)
			toDisconnect.emplace_back (id);
	for (int id : selected)
		if (_initialSelection.count (id) == 0 && target.insert (id).second)
			toConnect.emplace_back (id);

	// Validate the full target before touching any existing connection.
	const QString conflict = validateSelection (target);
	if (!conflict.isEmpty ())
	{
		_status -> setText (conflict);

		return;
	}

	QStringList failures;
	for (int id : toDisconnect)
		if (!_emulator.disconnectPeripheral (id))
			failures << tr ("Could not disconnect %1.").arg (peripheralName (id));

	// A replacement needs the old device to have vacated its port.
	if (failures.isEmpty ())
		for (int id : toConnect)
		{
			const PeripheralConnectionOptions options = _window.peripheralConnectionOptions (_emulator, id);
			if (!_emulator.connectPeripheral (id, options._attributes))
				failures << tr ("Could not connect %1.").arg (peripheralName (id));
		}

	if (failures.isEmpty () && connectedIds () == target)
	{
		QDialog::accept ();

		return;
	}

	// A failed operation can still change the core state. Use its actual connections
	// as the baseline for any retry.
	reloadFromComputer ();
	_status -> setText (failures.isEmpty ()
		? tr ("The connected peripherals differ from the requested selection.")
		: failures.join ('\n'));
}

// ---
void MCHEmul::QtMainWindow::PeripheralSelector::addPeripheral (const MCHEmul::IOPeripheral::Info& peripheral)
{
	if (_rows.count (peripheral._id) != 0)
		return;

	const auto name = peripheral._attributes.find ("Name");
	const auto description = peripheral._attributes.find ("Description");
	const auto manufacturer = peripheral._attributes.find ("Manufacturer");
	QStringList details;
	if (description != peripheral._attributes.end () && !description -> second.empty ())
		details << QString::fromStdString (description -> second);
	if (manufacturer != peripheral._attributes.end () && !manufacturer -> second.empty ())
		details << QString::fromStdString (manufacturer -> second);

	QTreeWidgetItem* item = new QTreeWidgetItem (_peripherals);
	item -> setFlags (Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsUserCheckable);
	item -> setData (0, Qt::UserRole, peripheral._id);
	item -> setData (1, Qt::UserRole, details.join (QStringLiteral (" / ")));
	item -> setText (0, name != peripheral._attributes.end () && !name -> second.empty ()
		? QString::fromStdString (name -> second) : tr ("Peripheral %1").arg (peripheral._id));
	_rows.emplace (peripheral._id, item);
}

// ---
void MCHEmul::QtMainWindow::PeripheralSelector::peripheralChanged (QTreeWidgetItem* item, int column)
{
	if (column != 0)
		return;

	_status -> clear ();
	if (item -> checkState (0) != Qt::Checked)
		return;

	const int id = item -> data (0, Qt::UserRole).toInt ();
	const PeripheralConnectionOptions options = _window.peripheralConnectionOptions (_emulator, id);
	if (!options._replaceOnCheck || options._resource.isEmpty ())
		return;

	const QSignalBlocker blocker (_peripherals);
	for (const auto& row : _rows)
		if (row.first != id && row.second -> checkState (0) == Qt::Checked &&
			_window.peripheralConnectionOptions (_emulator, row.first)._resource == options._resource)
			row.second -> setCheckState (0, Qt::Unchecked);
}

// ---
QString MCHEmul::QtMainWindow::PeripheralSelector::peripheralName (int id) const
{
	return (tr ("%1 (ID %2)").arg (_rows.at (id) -> text (0)).arg (id));
}

// ---
std::set <int> MCHEmul::QtMainWindow::PeripheralSelector::selectedIds () const
{
	std::set <int> result;
	for (const auto& row : _rows)
		if (row.second -> checkState (0) == Qt::Checked)
			result.insert (row.first);

	return (result);
}

// ---
std::set <int> MCHEmul::QtMainWindow::PeripheralSelector::connectedIds () const
{
	std::set <int> result;
	for (const auto& peripheral : _emulator.computer () -> peripherals ())
		if (_rows.count (peripheral.first) != 0)
			result.insert (peripheral.first);

	return (result);
}

// ---
QString MCHEmul::QtMainWindow::PeripheralSelector::validateSelection (const std::set <int>& target) const
{
	std::map <QString, int> resources;
	for (int id : target)
	{
		const PeripheralConnectionOptions options = _window.peripheralConnectionOptions (_emulator, id);
		if (options._resource.isEmpty ())
			continue;

		const auto resource = resources.emplace (options._resource, id);
		if (!resource.second)
			return (tr ("%1 and %2 both use %3.")
				.arg (peripheralName (resource.first -> second), peripheralName (id), options._resource));
	}

	return (QString ());
}

// ---
void MCHEmul::QtMainWindow::PeripheralSelector::reloadFromComputer ()
{
	const QSignalBlocker blocker (_peripherals);
	_initialSelection = connectedIds ();
	for (const auto& row : _rows)
	{
		const PeripheralConnectionOptions options = _window.peripheralConnectionOptions (_emulator, row.first);
		const QString description = row.second -> data (1, Qt::UserRole).toString ();
		QStringList details;
		details << tr ("ID %1").arg (row.first);
		if (!options._detail.isEmpty ())
			details << options._detail;
		if (!description.isEmpty ())
			details << description;
		row.second -> setText (1, details.join (QStringLiteral (" / ")));
		row.second -> setCheckState (0, _initialSelection.count (row.first) != 0 ? Qt::Checked : Qt::Unchecked);
	}
}

// ---
MCHEmul::QtMainWindow::QtMainWindow
	(const QString& title, MCHEmul::CommandBuilder* commandBuilder, const QString& userGuideFileName)
	: QMainWindow (),
	  _userGuideFileName (userGuideFileName),
	  _screenPanel (new QWidget (this)),
	  _performanceLabel (new QLabel (tr ("-- FPS | CPU -- %"))),
	  _connectAction (nullptr),
	  _runAction (nullptr),
	  _stopAction (nullptr),
	  _stepInstructionAction (nullptr),
	  _stepUntilStackAction (nullptr),
	  _softResetAction (nullptr),
	  _hardResetAction (nullptr),
	  _soundAction (nullptr),
	  _crtEffectAction (nullptr),
	  _queryActions (),
	  _inputMenu (nullptr),
	  _audioMenu (nullptr),
	  _helpMenu (nullptr),
	  _resultWindow (new ResultWindow (commandBuilder, this)),
	  _emulationTimer (new QTimer (this)),
	  _emulator (nullptr),
	  _inputScreen (nullptr),
	  _peripheralSelector (),
	  _pressedKeys (),
	  _leftButtonPressed (false)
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
	// Stop callbacks and close the selector before replacing its borrowed emulator.
	_emulationTimer -> stop ();
	if (_peripheralSelector != nullptr)
	{
		_peripheralSelector -> reject ();
		_peripheralSelector.clear ();
	}

	// SDL's event filter is process-wide. Remove it before changing the attached screen.
	if (_inputScreen != nullptr)
		SDL_SetEventFilter (nullptr, nullptr);

	_emulator = emulator;
	MCHEmul::Computer* machine = 
		(_emulator == nullptr) ? nullptr : _emulator -> computer ();
	_resultWindow -> setComputer (machine);
	_inputScreen = 
		(machine == nullptr) ? nullptr : machine -> screen ();
	_pressedKeys.clear ();
	_leftButtonPressed = false;

	if (_inputScreen != nullptr)
	{
		SDL_SetEventFilter (&QtMainWindow::filterNativeInput, nullptr);
		_screenPanel -> setFocus (Qt::OtherFocusReason);
	}

	updateControlActions ();
	updateDeviceActions ();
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
const MCHEmul::Computer* MCHEmul::QtMainWindow::computer () const
{
	return ((_emulator == nullptr) ? nullptr : _emulator -> computer ());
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
QMenu* MCHEmul::QtMainWindow::addMachineMenu (const QString& title)
{
	QMenu* menu = new QMenu (title, menuBar ());
	menuBar () -> insertMenu (_helpMenu -> menuAction (), menu);

	return (menu);
}

// ---
void MCHEmul::QtMainWindow::showCommandResult (const QString& title, const std::string& command)
{
	_resultWindow -> showQuery (title, command);
}

// ---
MCHEmul::QtMainWindow::PeripheralConnectionOptions MCHEmul::QtMainWindow::peripheralConnectionOptions
	(const MCHEmul::Emulator&, int) const
{
	return (PeripheralConnectionOptions { });
}

// ---
void MCHEmul::QtMainWindow::connectPeripheral ()
{
	if (_emulator == nullptr || _peripheralSelector != nullptr)
		return;

	_peripheralSelector = new PeripheralSelector (*this, *_emulator);
	_peripheralSelector -> open ();
}

// ---
void MCHEmul::QtMainWindow::exitApplication ()
{
	close ();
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
void MCHEmul::QtMainWindow::softReset ()
{
	requestReset (0);
}

// ---
void MCHEmul::QtMainWindow::hardReset ()
{
	requestReset (2);
}

// ---
void MCHEmul::QtMainWindow::showConnectedDevices ()
{
	showCommandResult (tr ("Connected Devices"), "PERIPHERALS");
}

// ---
void MCHEmul::QtMainWindow::toggleSound ()
{
	if (_emulator != nullptr)
	{
		MCHEmul::SoundSystem* sound = _emulator -> computer () -> sound ();
		if (sound != nullptr)
			sound -> setSilence (!sound -> silence ());
	}

	updateDeviceActions ();
}

// ---
void MCHEmul::QtMainWindow::toggleCRTEffect ()
{
	if (_emulator != nullptr)
	{
		MCHEmul::Screen* screen = _emulator -> computer () -> screen ();
		if (screen != nullptr)
			screen -> setCRTEffect (!screen -> crtEffect ());
	}

	updateDeviceActions ();
}

// ---
void MCHEmul::QtMainWindow::showCPUInspector ()
{
	showCommandResult (tr ("CPU"), "CPUSTATUS");
}

// ---
void MCHEmul::QtMainWindow::showMemoryInspector ()
{
	showCommandResult (tr ("Memory"), "MEMORYSTR");
}

// ---
void MCHEmul::QtMainWindow::showBreakpoints ()
{
	showCommandResult (tr ("Breakpoints"), "BREAKS");
}

// ---
void MCHEmul::QtMainWindow::showChipInspector ()
{
	showCommandResult (tr ("Chips"), "CHIPS");
}

// ---
void MCHEmul::QtMainWindow::showInterrupts ()
{
	showCommandResult (tr ("Interrupts"), "INTERRUPTS");
}

// ---
void MCHEmul::QtMainWindow::showHooks ()
{
	showCommandResult (tr ("Hooks"), "HOOKS");
}

// ---
void MCHEmul::QtMainWindow::openUserGuide ()
{
	if (_userGuideFileName.isEmpty ())
		return;

	// The build and installer place the guide beside the executable. The working
	// directory also supports launching from an assembled runtime folder.
	QFileInfo guide (QDir (QCoreApplication::applicationDirPath ()), _userGuideFileName);
	if (!guide.isFile ())
		guide.setFile (QDir::current (), _userGuideFileName);

	if (!guide.isFile ())
		QMessageBox::warning (this, tr ("User Guide"), tr ("%1 could not be found.").arg (_userGuideFileName));
	else if (!QDesktopServices::openUrl (QUrl::fromLocalFile (guide.absoluteFilePath ())))
		QMessageBox::warning (this, tr ("User Guide"), tr ("%1 could not be opened.").arg (_userGuideFileName));
}

// ---
void MCHEmul::QtMainWindow::showCommandReference ()
{
	showCommandResult (tr ("Command Reference"), "HELP");
}

// ---
void MCHEmul::QtMainWindow::showAbout ()
{
	static const int resources = ::QT_MANGLE_NAMESPACE (qInitResources_qtconsole) ();
	Q_UNUSED (resources);

	QDialog* dialog = new QDialog (this);
	dialog -> setWindowTitle (tr ("About %1").arg (windowTitle ()));
	dialog -> setAttribute (Qt::WA_DeleteOnClose);
	dialog -> setAttribute (Qt::WA_QuitOnClose, false);
	dialog -> setWindowFlag (Qt::WindowContextHelpButtonHint, false);

	QLabel* logo = new QLabel (dialog);
	QPixmap image (QStringLiteral (":/qtconsole/argos-logo.png"));
	const qreal pixelRatio = devicePixelRatioF ();
	image = image.scaledToWidth (qRound (144 * pixelRatio), Qt::SmoothTransformation);
	image.setDevicePixelRatio (pixelRatio);
	logo -> setPixmap (image);

	QLabel* author = new QLabel (QStringLiteral ("Ignacio Cea Forni\u00E9s"), dialog);
	QLabel* email = new QLabel (QStringLiteral ("ignacio.cea.fornies@telefonica.net"), dialog);
	QLabel* repository = new QLabel (QStringLiteral (
		"<a href=\"https://github.com/Commnets/EMULATORS\">"
		"github.com/Commnets/EMULATORS</a>"), dialog);
	repository -> setTextFormat (Qt::RichText);
	repository -> setTextInteractionFlags (Qt::TextBrowserInteraction);
	repository -> setOpenExternalLinks (true);
	QLabel* version = new QLabel (tr ("Version %1").arg (QStringLiteral ("2.0.000")), dialog);

	QDialogButtonBox* buttons = new QDialogButtonBox (QDialogButtonBox::Close, dialog);
	connect (buttons, &QDialogButtonBox::rejected, dialog, &QDialog::reject);

	QVBoxLayout* layout = new QVBoxLayout (dialog);
	for (QLabel* label : { logo, author, email, repository, version })
	{
		label -> setAlignment (Qt::AlignCenter);
		layout -> addWidget (label);
	}

	layout -> addSpacing (8);
	layout -> addWidget (buttons, 0, Qt::AlignHCenter);
	dialog -> open ();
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
void MCHEmul::QtMainWindow::createMenus ()
{
	QMenu* file = menuBar () -> addMenu (tr ("&File"));
	_connectAction = file -> addAction (tr ("Connect..."));
	connect (_connectAction, &QAction::triggered, this, &QtMainWindow::connectPeripheral);
	addPendingAction (*file, tr ("Load..."), this, &QtMainWindow::loadFile);
	addPendingAction (*file, tr ("Save As..."), this, &QtMainWindow::saveFileAs);
	file -> addSeparator ();
	connect (file -> addAction (tr ("Exit")), &QAction::triggered, this, &QtMainWindow::exitApplication);

	QMenu* control = menuBar () -> addMenu (tr ("&Control"));
	_runAction = control -> addAction (tr ("Run"));
	_stopAction = control -> addAction (tr ("Stop"));
	connect (_runAction, &QAction::triggered, this, &QtMainWindow::runEmulation);
	connect (_stopAction, &QAction::triggered, this, &QtMainWindow::stopEmulation);
	control -> addSeparator ();
	_stepInstructionAction = control -> addAction (tr ("Step Instruction"));
	_stepUntilStackAction = control -> addAction (tr ("Step Until Stack"));
	connect (_stepInstructionAction, &QAction::triggered, this, &QtMainWindow::stepInstruction);
	connect (_stepUntilStackAction, &QAction::triggered, this, &QtMainWindow::stepUntilStack);
	control -> addSeparator ();
	_softResetAction = control -> addAction (tr ("Soft Reset"));
	_hardResetAction = control -> addAction (tr ("Hard Reset"));
	connect (_softResetAction, &QAction::triggered, this, &QtMainWindow::softReset);
	connect (_hardResetAction, &QAction::triggered, this, &QtMainWindow::hardReset);
	addPendingAction (*control, tr ("Speed..."), this, &QtMainWindow::showSpeedSettings);
	updateControlActions ();

	QMenu* devices = menuBar () -> addMenu (tr ("Devices"));
	addQueryAction (*devices, tr ("Connected Devices..."), this, &QtMainWindow::showConnectedDevices);
	devices -> addSeparator ();
	addPendingAction (*devices, tr ("Disk Drives..."), this, &QtMainWindow::showDiskDrives);
	addPendingAction (*devices, tr ("Datasette..."), this, &QtMainWindow::showDatasette);
	addPendingAction (*devices, tr ("Cartridge..."), this, &QtMainWindow::showCartridge);
	addPendingAction (*devices, tr ("Printers..."), this, &QtMainWindow::showPrinters);

	_inputMenu = devices -> addMenu (tr ("Input"));
	addPendingAction (*_inputMenu, tr ("Assign Joystick..."), this, &QtMainWindow::assignJoystick);

	_audioMenu = devices -> addMenu (tr ("Audio"));
	_soundAction = _audioMenu -> addAction (tr ("Sound"));
	_soundAction -> setCheckable (true);
	connect (_soundAction, &QAction::triggered, this, &QtMainWindow::toggleSound);

	QMenu* view = menuBar () -> addMenu (tr ("View"));
	_crtEffectAction = view -> addAction (tr ("CRT Effect"));
	_crtEffectAction -> setCheckable (true);
	connect (_crtEffectAction, &QAction::triggered, this, &QtMainWindow::toggleCRTEffect);
	addPendingAction (*view, tr ("Grid..."), this, &QtMainWindow::configureGrid);
	view -> addSeparator ();
	addPendingAction (*view, tr ("Save Screenshot..."), this, &QtMainWindow::saveScreenshot);

	QMenu* debug = menuBar () -> addMenu (tr ("Debug"));
	QMenu* cpu = debug -> addMenu (tr ("CPU"));
	addQueryAction (*cpu, tr ("Inspect..."), this, &QtMainWindow::showCPUInspector);
	addPendingAction (*cpu, tr ("Edit Register..."), this, &QtMainWindow::editCPURegister);
	addPendingAction (*cpu, tr ("Set Program Counter..."), this, &QtMainWindow::setProgramCounter);

	QMenu* memory = debug -> addMenu (tr ("Memory"));
	addQueryAction (*memory, tr ("Inspect..."), this, &QtMainWindow::showMemoryInspector);
	addPendingAction (*memory, tr ("Decompile..."), this, &QtMainWindow::decompileMemory);
	addPendingAction (*memory, tr ("Memory Analysis..."), this, &QtMainWindow::analyzeMemory);

	addQueryAction (*debug, tr ("Breakpoints..."), this, &QtMainWindow::showBreakpoints);
	debug -> addSeparator ();
	addQueryAction (*debug, tr ("Chips..."), this, &QtMainWindow::showChipInspector);
	addPendingAction (*debug, tr ("Graphics..."), this, &QtMainWindow::showGraphicsInspector);
	addQueryAction (*debug, tr ("Interrupts..."), this, &QtMainWindow::showInterrupts);
	debug -> addSeparator ();
	addPendingAction (*debug, tr ("Trace..."), this, &QtMainWindow::showTraceSettings);
	addQueryAction (*debug, tr ("Hooks..."), this, &QtMainWindow::showHooks);

	_helpMenu = menuBar () -> addMenu (tr ("&Help"));
	QAction* userGuide = _helpMenu -> addAction (tr ("User Guide"));
	userGuide -> setEnabled (!_userGuideFileName.isEmpty ());
	connect (userGuide, &QAction::triggered, this, &QtMainWindow::openUserGuide);
	addQueryAction (*_helpMenu, tr ("Command Reference"), this, &QtMainWindow::showCommandReference);
	_helpMenu -> addSeparator ();
	connect (_helpMenu -> addAction (tr ("About")), &QAction::triggered, this, &QtMainWindow::showAbout);

	updateDeviceActions ();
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
	// Reduced native pixel steps let us search for a panel with the exact source ratio.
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
void MCHEmul::QtMainWindow::updateDeviceActions ()
{
	const MCHEmul::Computer* machine = computer ();
	const MCHEmul::SoundSystem* sound = 
		(machine == nullptr) ? nullptr : machine -> sound ();
	const MCHEmul::Screen* screen = 
		(machine == nullptr) ? nullptr : machine -> screen ();

	_soundAction -> setEnabled (sound != nullptr);
	_soundAction -> setChecked (sound != nullptr && !sound -> silence ());
	_crtEffectAction -> setEnabled (screen != nullptr);
	_crtEffectAction -> setChecked (screen != nullptr && screen -> crtEffect ());
	_connectAction -> setEnabled (machine != nullptr);
	for (QAction* action : _queryActions)
		action -> setEnabled (machine != nullptr);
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
