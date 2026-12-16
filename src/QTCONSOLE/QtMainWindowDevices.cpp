#include <QTCONSOLE/QtMainWindow.hpp>
#include <CORE/Computer.hpp>
#include <CORE/DatasettePeripherals.hpp>
#include <CORE/OSIO.hpp>
#include <CORE/Screen.hpp>
#include <CORE/Sound.hpp>
#include <CORE/Typewriter.hpp>
#include <QAction>
#include <QtCore/QFileInfo>
#include <QtCore/QSignalBlocker>
#include <QtCore/QStringList>
#include <QtCore/QTimer>
#include <QtCore/QUrl>
#include <QtGui/QDesktopServices>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QFormLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLayout>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QTreeWidget>
#include <climits>
#include <map>

// ---
MCHEmul::QtMainWindow::DatasetteWindow::DatasetteWindow (MCHEmul::QtMainWindow& window)
	: QDialog (&window),
	  _window (window),
	  _media (new QLabel (this)),
	  _position (new QLabel (this)),
	  _motor (new QLabel (this)),
	  _status (new QLabel (this)),
	  _buttons ()
{
	setWindowTitle (tr ("Datasette"));
	setAttribute (Qt::WA_DeleteOnClose);
	setAttribute (Qt::WA_QuitOnClose, false);
	_media -> setTextFormat (Qt::PlainText);
	_media -> setWordWrap (true);
	_status -> setWordWrap (true);

	QFormLayout* form = new QFormLayout;
	form -> addRow (tr ("Tape"), _media);
	form -> addRow (tr ("Position"), _position);
	form -> addRow (tr ("Motor"), _motor);

	QHBoxLayout* transport = new QHBoxLayout;
	const std::pair <const char*, QString> controls [] =
		{ { "PLAY", tr ("Play") }, { "STOP", tr ("Stop") },
		  { "REWIND", tr ("Rewind") }, { "FORWARD", tr ("Forward") } };
	for (const auto& control : controls)
	{
		const QString name = QString::fromLatin1 (control.first);
		QPushButton* button = new QPushButton (control.second, this);
		button -> setAutoDefault (false);
		transport -> addWidget (button);
		_buttons.emplace (name, button);
		connect (button, &QPushButton::clicked, this, [this, name] () { pressButton (name); });
	}

	QDialogButtonBox* buttons = new QDialogButtonBox (QDialogButtonBox::Close, this);
	connect (buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	QVBoxLayout* layout = new QVBoxLayout (this);
	layout -> addLayout (form);
	layout -> addLayout (transport);
	layout -> addWidget (_status);
	layout -> addWidget (buttons);

	// The motor may change in a later emulation slice, after the KERNAL sees Play.
	QTimer* timer = new QTimer (this);
	connect (timer, &QTimer::timeout, this, [this] () { if (isVisible ()) updateStatus (); });
	timer -> start (500);
	updateStatus ();
}

// ---
MCHEmul::DatasettePeripheral* MCHEmul::QtMainWindow::DatasetteWindow::connectedDatasette () const
{
	const MCHEmul::Computer* machine = _window.computer ();
	if (machine != nullptr)
		// Use the same selection as the console's DATASETTE command.
		for (const auto& peripheral : machine -> peripherals ())
			if (auto* datasette = dynamic_cast <MCHEmul::DatasettePeripheral*> (peripheral.second))
				return (datasette);

	return (nullptr);
}

// ---
std::map <QString, int> MCHEmul::QtMainWindow::DatasetteWindow::transportCommands
	(const MCHEmul::DatasettePeripheral& datasette) const
{
	std::map <QString, int> result;
	for (const std::string& entry : datasette.commandDescriptions ())
	{
		const QString description = QString::fromStdString (entry);
		const int separator = description.indexOf (':');
		if (separator < 0)
			continue;

		// Command numbers are local to the peripheral. For example, 4 can mean Stop or Eject.
		bool valid = false;
		const int id = description.left (separator).toInt (&valid);
		const QString name = description.mid (separator + 1).trimmed ().toUpper ();
		if (valid && _buttons.count (name) != 0)
			result.emplace (name, id);
	}

	return (result);
}

// ---
void MCHEmul::QtMainWindow::DatasetteWindow::updateStatus ()
{
	const MCHEmul::DatasettePeripheral* datasette = connectedDatasette ();
	const bool mounted = datasette != nullptr && datasette -> hasDataLoaded ();
	const auto* standard = dynamic_cast <const MCHEmul::StandardDatasette*> (datasette);
	const bool stopped = standard == nullptr || standard -> status () == MCHEmul::StandardDatasette::Status::_STOPPED;
	const std::map <QString, int> commands = (datasette == nullptr)
		? std::map <QString, int> () : transportCommands (*datasette);
	for (const auto& button : _buttons)
		button.second -> setEnabled (commands.count (button.first) != 0 &&
			(button.first == QStringLiteral ("STOP") || (mounted && stopped)));

	if (mounted)
		_media -> setText (datasette -> data ()._name.empty ()
			? tr ("Tape mounted") : QString::fromStdString (datasette -> data ()._name));
	else
		_media -> setText (datasette == nullptr
			? tr ("Connect a datasette using File > Connect.") : tr ("Mount a tape using File > Load."));

	// Read only the counters. getInfoStructure() also copies the emulated tape blocks.
	QString position = tr ("--");
	if (mounted && standard != nullptr)
		position = standard -> dataCounter () >= standard -> data ()._data.size ()
			? tr ("End of tape") : tr ("Block %1, byte %2")
				.arg (static_cast <qulonglong> (standard -> dataCounter () + 1))
				.arg (static_cast <qulonglong> (standard -> elementCounter ()));
	_position -> setText (position);
	_motor -> setText (datasette == nullptr ? tr ("--") : (datasette -> motorOff () ? tr ("Off") : tr ("On")));
	if (datasette == nullptr)
		_status -> clear ();
}

// ---
void MCHEmul::QtMainWindow::DatasetteWindow::pressButton (const QString& name)
{
	// File > Connect can replace the peripheral while this window is open.
	MCHEmul::DatasettePeripheral* datasette = connectedDatasette ();
	if (datasette != nullptr)
	{
		const std::map <QString, int> commands = transportCommands (*datasette);
		const auto command = commands.find (name);
		_status -> setText (command != commands.end () && datasette -> executeCommand (command -> second, { })
			? QString () : tr ("The datasette cannot perform this action in its current state."));
	}

	updateStatus ();
}

// ---
MCHEmul::QtMainWindow::TypewriterWindow::TypewriterWindow (QtMainWindow& window)
	: QDialog (&window),
	  _window (window),
	  _status (new QLabel (this)),
	  _position (new QLabel (this)),
	  _play (new QPushButton (tr ("Play"), this)),
	  _stop (new QPushButton (tr ("Stop"), this)),
	  _beginning (new QPushButton (tr ("Beginning"), this))
{
	setWindowTitle (tr ("Typewriter"));
	setAttribute (Qt::WA_DeleteOnClose);
	setAttribute (Qt::WA_QuitOnClose, false);
	_status -> setWordWrap (true);
	setMinimumWidth (400);
	_status -> setMinimumHeight (_status -> fontMetrics ().lineSpacing () * 3);

	QFormLayout* form = new QFormLayout;
	form -> addRow (tr ("Status"), _status);
	form -> addRow (tr ("Events processed"), _position);

	QHBoxLayout* transport = new QHBoxLayout;
	const struct
	{
		QPushButton* button;
		int command;
	} controls [] =
		{ { _play, MCHEmul::Typewriter::_PLAY },
		  { _stop, MCHEmul::Typewriter::_STOP },
		  { _beginning, MCHEmul::Typewriter::_BEGINNING } };

	for (const auto& control : controls)
	{
		control.button -> setAutoDefault (false);
		transport -> addWidget (control.button);
		connect (control.button, &QPushButton::clicked, this,
			[this, control] () { pressButton (control.command, *control.button); });
	}

	QDialogButtonBox* buttons = new QDialogButtonBox (QDialogButtonBox::Close, this);
	connect (buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	QVBoxLayout* layout = new QVBoxLayout (this);
	layout -> addLayout (form);
	layout -> addLayout (transport);
	layout -> addWidget (buttons);

	QTimer* timer = new QTimer (this);
	connect (timer, &QTimer::timeout, this, &TypewriterWindow::updateStatus);
	timer -> start (500);
	updateStatus ();
}

// ---
MCHEmul::Typewriter* MCHEmul::QtMainWindow::TypewriterWindow::connectedTypewriter () const
{
	MCHEmul::Computer* machine = (_window._emulator == nullptr)
		? nullptr : _window._emulator -> computer ();
	return (machine == nullptr ? nullptr :
		dynamic_cast <MCHEmul::Typewriter*> (machine -> peripheral (MCHEmul::Typewriter::_ID)));
}

// ---
void MCHEmul::QtMainWindow::TypewriterWindow::updateStatus ()
{
	const MCHEmul::Typewriter* typewriter = connectedTypewriter ();
	const bool loaded = typewriter != nullptr && typewriter -> eventCount () != 0;
	const bool running = typewriter != nullptr && typewriter -> running ();
	const bool atBoundary = loaded && typewriter -> atKeystrokeBoundary ();

	_play -> setEnabled (loaded && !running);
	_stop -> setEnabled (running);
	_beginning -> setEnabled (atBoundary && !running && typewriter -> eventPosition () != 0);

	_position -> setText (loaded ? tr ("%1 of %2")
		.arg (static_cast <qulonglong> (typewriter -> eventPosition ()))
		.arg (static_cast <qulonglong> (typewriter -> eventCount ())) : tr ("--"));

	if (typewriter == nullptr)
		_status -> setText (tr ("Connect a Typewriter using File > Connect."));
	else if (!loaded)
		_status -> setText (tr ("Load a keystroke file using File > Load."));
	else if (running)
		_status -> setText (tr ("Playing"));
	else if (!atBoundary)
		_status -> setText (tr ("Stopped during a keystroke. Resume playback to release its keys."));
	else
		_status -> setText (tr ("Stopped"));
}

// ---
void MCHEmul::QtMainWindow::TypewriterWindow::pressButton (int command, QPushButton& button)
{
	// Playback may have advanced since the last timer refresh.
	updateStatus ();
	if (!button.isEnabled ())
		return;

	if (MCHEmul::Typewriter* typewriter = connectedTypewriter ())
		typewriter -> executeCommand (command, { });

	updateStatus ();
}

// ---
MCHEmul::QtMainWindow::PrintersWindow::PrintersWindow (QtMainWindow& window)
	: QDialog (&window),
	  _window (window),
	  _printers (new QComboBox (this)),
	  _fileName (new QLabel (this)),
	  _openFolder (new QPushButton (tr ("Open Output Folder"), this)),
	  _finishPage (new QPushButton (tr ("Finish Page"), this)),
	  _status (new QLabel (this))
{
	setWindowTitle (tr ("Printers"));
	setAttribute (Qt::WA_DeleteOnClose);

	_fileName -> setTextFormat (Qt::PlainText);
	_fileName -> setTextInteractionFlags (Qt::TextSelectableByMouse);
	_fileName -> setWordWrap (true);

	QFormLayout* form = new QFormLayout;
	form -> addRow (tr ("Printer"), _printers);
	form -> addRow (tr ("Output file"), _fileName);

	QDialogButtonBox* buttons = new QDialogButtonBox (QDialogButtonBox::Close, this);
	QPushButton* reload = buttons -> addButton (tr ("Refresh"), QDialogButtonBox::ActionRole);
	buttons -> addButton (_openFolder, QDialogButtonBox::ActionRole);
	buttons -> addButton (_finishPage, QDialogButtonBox::ActionRole);

	QVBoxLayout* layout = new QVBoxLayout (this);
	layout -> addLayout (form);
	layout -> addWidget (_status);
	layout -> addWidget (buttons);

	connect (_printers, QOverload <int>::of (&QComboBox::currentIndexChanged),
		this, &PrintersWindow::updateSelection);
	connect (_openFolder, &QPushButton::clicked, this, &PrintersWindow::openOutputFolder);
	connect (_finishPage, &QPushButton::clicked, this, &PrintersWindow::finishPage);
	connect (reload, &QPushButton::clicked, this, &PrintersWindow::refresh);
	connect (buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

// ---
void MCHEmul::QtMainWindow::PrintersWindow::refresh ()
{
	const QVariant selected = _printers -> currentData ();
	{
		const QSignalBlocker blocker (_printers);
		_printers -> clear ();
		for (const PrinterInfo& printer : _window.connectedPrinters ())
			_printers -> addItem (printer._deviceNumber < 0
				? printer._description
				: tr ("%1 (IEC %2)").arg (printer._description).arg (printer._deviceNumber),
				printer._id);

		const int index = _printers -> findData (selected);
		_printers -> setCurrentIndex (index >= 0 ? index : 0);
	}

	updateSelection ();
}

// ---
bool MCHEmul::QtMainWindow::PrintersWindow::selectedPrinter (PrinterInfo& printer) const
{
	if (_printers -> currentIndex () < 0)
		return (false);

	const int id = _printers -> currentData ().toInt ();
	for (const PrinterInfo& connected : _window.connectedPrinters ())
		if (connected._id == id)
		{
			printer = connected;
			return (true);
		}

	return (false);
}

// ---
void MCHEmul::QtMainWindow::PrintersWindow::updateSelection ()
{
	PrinterInfo printer { };
	const bool selected = selectedPrinter (printer);

	_fileName -> setText (selected ? printer._fileName : QString ());
	_openFolder -> setEnabled (selected && !printer._fileName.isEmpty ());
	_finishPage -> setEnabled (selected && printer._canFinishPage);
	_status -> setText (_printers -> count () == 0
		? tr ("Connect a printer using File > Connect.") : QString ());
}

// ---
void MCHEmul::QtMainWindow::PrintersWindow::openOutputFolder ()
{
	PrinterInfo printer { };
	if (!selectedPrinter (printer))
	{
		refresh ();
		return;
	}

	_status -> clear ();
	if (printer._fileName.isEmpty () || !QDesktopServices::openUrl
		(QUrl::fromLocalFile (QFileInfo (printer._fileName).absolutePath ())))
		_status -> setText (tr ("Could not open the output folder."));
}

// ---
void MCHEmul::QtMainWindow::PrintersWindow::finishPage ()
{
	PrinterInfo printer { };
	if (!selectedPrinter (printer))
	{
		refresh ();
		return;
	}

	// Printing can continue while the dialog is open, including partial line output.
	if (!printer._canFinishPage)
	{
		updateSelection ();
		_status -> setText (tr ("The printer cannot finish the page yet."));
		return;
	}

	MCHEmul::InfoStructure result;
	const bool executed = _window._resultWindow -> executeAction
		("PERCOMMAND", { { "00", std::to_string (printer._id) }, { "01", "2" } }, result);
	updateSelection ();
	if (executed && result.attribute ("ERROR") == "No errors")
		_status -> setText (tr ("Page finished."));
	else
		_status -> setText (executed ? QString::fromStdString (result.attribute ("ERROR"))
			: tr ("Could not finish the page."));
}

// ---
MCHEmul::QtMainWindow::JoystickAssignmentWindow::JoystickAssignmentWindow (QtMainWindow& window)
	: QDialog (&window),
	  _window (window),
	  _joysticks (new QTreeWidget (this)),
	  _source (new QSpinBox (this)),
	  _destination (new QSpinBox (this)),
	  _status (new QLabel (this))
{
	setWindowTitle (tr ("Assign Joystick"));
	setAttribute (Qt::WA_DeleteOnClose);

	_joysticks -> setRootIsDecorated (false);
	_joysticks -> setHeaderLabels ({ tr ("Source"), tr ("Detected"), tr ("Destination") });
	const unsigned int ports = _window.joystickPortCount ();
	if (ports == 0)
	{
		_source -> setRange (INT_MIN, INT_MAX);
		_destination -> setRange (INT_MIN, INT_MAX);
	}
	else
	{
		// Zero restores the source's default mapping. Ports are numbered from one in the dialog.
		_source -> setRange (0, INT_MAX);
		_destination -> setRange (0, (int) ports);
		_destination -> setSpecialValueText (tr ("Default"));
		_destination -> setPrefix (tr ("Port "));
	}
	_status -> setWordWrap (true);

	QFormLayout* form = new QFormLayout;
	form -> addRow (tr ("Source"), _source);
	form -> addRow (tr ("Destination"), _destination);

	QDialogButtonBox* buttons = new QDialogButtonBox (QDialogButtonBox::Close, this);
	QPushButton* apply = buttons -> addButton (QDialogButtonBox::Apply);
	QPushButton* reload = buttons -> addButton (tr ("Refresh"), QDialogButtonBox::ActionRole);

	QVBoxLayout* layout = new QVBoxLayout (this);
	layout -> addWidget (_joysticks);
	layout -> addLayout (form);
	layout -> addWidget (_status);
	layout -> addWidget (buttons);

	connect (_joysticks, &QTreeWidget::currentItemChanged, this,
		[this] (QTreeWidgetItem* item, QTreeWidgetItem*)
		{
			if (item != nullptr)
			{
				const int source = item -> data (0, Qt::UserRole).toInt ();
				_source -> setValue (source);
				selectDestination (source, item -> data (2, Qt::UserRole).toInt ());
			}
		});
	connect (apply, &QPushButton::clicked, this, &JoystickAssignmentWindow::applyAssignment);
	connect (reload, &QPushButton::clicked, this, [this] () { refresh (); });
	connect (buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

// ---
QString MCHEmul::QtMainWindow::JoystickAssignmentWindow::destinationText
	(int source, int destination) const
{
	const unsigned int ports = _window.joystickPortCount ();
	if (ports == 0)
		return ((source == destination)
			? tr ("Default (%1)").arg (source) : QString::number (destination));

	const QString port = (destination >= 0 && destination < (int) ports)
		? tr ("Port %1").arg (destination + 1) : tr ("Unused");

	return ((source == destination) ? tr ("Default (%1)").arg (port) : port);
}

// ---
void MCHEmul::QtMainWindow::JoystickAssignmentWindow::selectDestination
	(int source, int destination)
{
	const unsigned int ports = _window.joystickPortCount ();
	if (ports == 0)
		_destination -> setValue (destination);
	else
		_destination -> setValue ((source == destination || destination < 0 ||
			destination >= (int) ports) ? 0 : destination + 1);
}

// ---
bool MCHEmul::QtMainWindow::JoystickAssignmentWindow::refresh ()
{
	const QSignalBlocker blocker (_joysticks);
	_joysticks -> clear ();
	_status -> clear ();

	const MCHEmul::Computer* machine = _window.computer ();
	const MCHEmul::InputOSSystem* input =
		(machine == nullptr) ? nullptr : machine -> inputOSSystem ();
	if (input == nullptr)
	{
		_status -> setText (tr ("The emulator has no input device."));
		return (false);
	}

	const std::string id = std::to_string (input -> id ());
	MCHEmul::InfoStructure result;
	if (!_window._resultWindow -> executeAction ("DEVICES", { { "00", id } }, result))
	{
		_status -> setText (tr ("Could not read the joystick status."));
		return (false);
	}

	const MCHEmul::InfoStructure devices = result.infoStructure ("DEVICES");
	const QStringList entries = QString::fromStdString
		(devices.infoStructure (id).attribute ("JOYSTICKS")).split (',', Qt::SkipEmptyParts);

	// DEVICES lists detected joysticks. The conversion map also includes offline assignments.
	std::set <int> detected;
	for (const QString& entry : entries)
	{
		bool valid = false;
		const int source = entry.section ('(', 0, 0).toInt (&valid);
		if (valid)
			detected.insert (source);
	}

	const auto& assignments = input -> conversionJoystick ();
	std::set <int> sources = detected;
	for (const auto& assignment : assignments)
		sources.insert (assignment.first);

	for (int source : sources)
	{
		const auto assignment = assignments.find (source);
		const int destination = (assignment == assignments.end ()) ? source : assignment -> second;

		QTreeWidgetItem* row = new QTreeWidgetItem (_joysticks);
		row -> setText (0, QString::number (source));
		row -> setText (1, detected.count (source) != 0 ? tr ("Yes") : tr ("No"));
		row -> setText (2, destinationText (source, destination));
		row -> setData (0, Qt::UserRole, source);
		row -> setData (2, Qt::UserRole, destination);

		if (source == _source -> value ())
		{
			_joysticks -> setCurrentItem (row);
			if (_window.joystickPortCount () != 0)
				selectDestination (source, destination);
		}
	}

	if (sources.empty ())
		_status -> setText (tr ("No joysticks detected. You can enter an assignment below."));

	return (true);
}

// ---
void MCHEmul::QtMainWindow::JoystickAssignmentWindow::applyAssignment ()
{
	const int source = _source -> value ();
	const int value = _destination -> value ();
	const int destination = (_window.joystickPortCount () == 0)
		? value : ((value == 0) ? source : value - 1);

	const MCHEmul::Computer* machine = _window.computer ();
	const MCHEmul::InputOSSystem* input =
		(machine == nullptr) ? nullptr : machine -> inputOSSystem ();
	if (input == nullptr)
	{
		_status -> setText (tr ("The emulator has no input device."));
		return;
	}

	const auto& assignments = input -> conversionJoystick ();
	const auto assignment = assignments.find (source);
	const int oldDestination = (assignment == assignments.end ()) ? source : assignment -> second;

	MCHEmul::InfoStructure result;
	const bool executed = _window._resultWindow -> executeAction
		("ASSIGNJOY", { { "00", std::to_string (source) },
					   { "01", std::to_string (destination) } }, result);

	const std::string message = result.attribute ("ERROR");
	if (!executed || message != "No errors. Joystick assignment changed")
	{
		_status -> setText (executed && !message.empty ()
			? QString::fromStdString (message) : tr ("Could not assign the joystick."));
		return;
	}

	if (oldDestination != destination && _window._emulator != nullptr)
		_window.joystickAssignmentChanged (*_window._emulator, oldDestination, destination);

	if (refresh ())
		_status -> setText (source == destination
			? tr ("Joystick %1 uses its default assignment.").arg (source)
			: tr ("Joystick %1 assigned to %2.").arg (source).arg (destinationText (source, destination)));
}

// ---
void MCHEmul::QtMainWindow::showDatasette ()
{
	if (computer () == nullptr)
		return;

	if (_datasetteWindow == nullptr)
		_datasetteWindow = new DatasetteWindow (*this);

	// QDialog::open would block interaction with the emulated keyboard in the main window.
	_datasetteWindow -> show ();
	_datasetteWindow -> raise ();
	_datasetteWindow -> activateWindow ();
}

// ---
void MCHEmul::QtMainWindow::showTypewriter ()
{
	if (computer () == nullptr)
		return;

	if (_typewriterWindow == nullptr)
		_typewriterWindow = new TypewriterWindow (*this);

	_typewriterWindow -> show ();
	_typewriterWindow -> raise ();
	_typewriterWindow -> activateWindow ();
}

// ---
void MCHEmul::QtMainWindow::showPrinters ()
{
	if (computer () == nullptr)
		return;

	if (_printersWindow == nullptr)
		_printersWindow = new PrintersWindow (*this);

	_printersWindow -> refresh ();
	_printersWindow -> show ();
	_printersWindow -> raise ();
	_printersWindow -> activateWindow ();
}

// ---
void MCHEmul::QtMainWindow::assignJoystick ()
{
	const MCHEmul::Computer* machine = computer ();
	if (machine == nullptr || machine -> inputOSSystem () == nullptr)
		return;

	if (_joystickAssignmentWindow == nullptr)
		_joystickAssignmentWindow = new JoystickAssignmentWindow (*this);

	_joystickAssignmentWindow -> refresh ();
	_joystickAssignmentWindow -> show ();
	_joystickAssignmentWindow -> raise ();
	_joystickAssignmentWindow -> activateWindow ();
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
	_saveScreenshotAction -> setEnabled (screen != nullptr);
	updateGridAction ();
	_connectAction -> setEnabled (machine != nullptr);
	_loadAction -> setEnabled (machine != nullptr);
	updateSaveAsAction ();
	_datasetteAction -> setEnabled (machine != nullptr);
	_assignJoystickAction -> setEnabled (machine != nullptr && machine -> inputOSSystem () != nullptr);
	for (QAction* action : _queryActions)
		action -> setEnabled (machine != nullptr);
}
