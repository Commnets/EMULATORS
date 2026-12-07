#include <QTCONSOLE/QtMainWindow.hpp>
#include <ASSEMBLER/ByteCode.hpp>
#include <CORE/Command.hpp>
#include <CORE/Computer.hpp>
#include <CORE/ComputerHook.hpp>
#include <CORE/CPU.hpp>
#include <CORE/CPUInterrupt.hpp>
#include <CORE/DatasettePeripherals.hpp>
#include <CORE/FileIO.hpp>
#include <CORE/FmterBuilder.hpp>
#include <CORE/Memory.hpp>
#include <CORE/OSIO.hpp>
#include <CORE/Screen.hpp>
#include <CORE/Sound.hpp>
#include <QAction>
#include <QActionGroup>
#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QEvent>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QRegularExpression>
#include <QtCore/QSaveFile>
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
#include <QtGui/QImage>
#include <QtGui/QKeyEvent>
#include <QtGui/QMouseEvent>
#include <QtGui/QPixmap>
#include <QtGui/QScreen>
#include <QtGui/QWindow>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QFormLayout>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QInputDialog>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLayout>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QMenu>
#include <QtWidgets/QMenuBar>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QStatusBar>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QTreeWidget>
#include <algorithm>
#include <chrono>
#include <climits>
#include <map>
#include <numeric>

// Refer to the rcc initializer so the linker pulls the resources from the static library.
extern int QT_MANGLE_NAMESPACE (qInitResources_qtconsole) ();

thread_local bool MCHEmul::QtMainWindow::_pushingPanelInput = false;

// ---
MCHEmul::QtMainWindow::ResultWindow::ResultWindow
	(MCHEmul::CommandBuilder* commandBuilder, MCHEmul::QtMainWindow& window)
	: QDialog (&window),
	  MCHEmul::CommandExecuter (0, commandBuilder),
	  _window (window),
	  _output (new QPlainTextEdit (this)),
	  _rangePanel (new QWidget (this)),
	  _rangeAddress (new QLineEdit (_rangePanel)),
	  _rangeCount (new QLineEdit (_rangePanel)),
	  _rangeEnd (new QLineEdit (_rangePanel)),
	  _rangeLimit (new QComboBox (_rangePanel)),
	  _rangeCountLabel (new QLabel (tr ("Number of bytes"), _rangePanel)),
	  _rangeError (new QLabel (_rangePanel)),
	  _rangeButton (new QPushButton (_rangePanel)),
	  _refreshButton (new QPushButton (tr ("Refresh"), this)),
	  _computer (nullptr),
	  _command (),
	  _rangeMode (RangeMode::_NONE)
{
	setAttribute (Qt::WA_QuitOnClose, false);
	// The console formatters rely on column alignment in listings and memory dumps.
	_output -> setReadOnly (true);
	_output -> setLineWrapMode (QPlainTextEdit::NoWrap);
	_output -> setFont (QFontDatabase::systemFont (QFontDatabase::FixedFont));

	QLabel* addressLabel = new QLabel (tr ("Start address"), _rangePanel);
	addressLabel -> setBuddy (_rangeAddress);
	_rangeCountLabel -> setBuddy (_rangeCount);

	_rangeLimit -> addItem (tr ("Number of bytes"), false);
	_rangeLimit -> addItem (tr ("End address"), true);
	_rangeEnd -> hide ();
	connect (_rangeLimit, QOverload <int>::of (&QComboBox::currentIndexChanged), this,
		[this] ()
		{
			const bool byEnd = _rangeLimit -> currentData ().toBool ();
			_rangeCount -> setVisible (!byEnd);
			_rangeEnd -> setVisible (byEnd);
			_rangeError -> hide ();
		});

	_rangeButton -> setAutoDefault (false);
	connect (_rangeButton, &QPushButton::clicked, this, &ResultWindow::refreshRange);
	connect (_rangeAddress, &QLineEdit::returnPressed, this, &ResultWindow::refreshRange);
	connect (_rangeCount, &QLineEdit::returnPressed, this, &ResultWindow::refreshRange);
	connect (_rangeEnd, &QLineEdit::returnPressed, this, &ResultWindow::refreshRange);

	QHBoxLayout* fields = new QHBoxLayout;
	fields -> addWidget (addressLabel);
	fields -> addWidget (_rangeAddress);
	fields -> addWidget (_rangeCountLabel);
	fields -> addWidget (_rangeLimit);
	fields -> addWidget (_rangeCount);
	fields -> addWidget (_rangeEnd);
	fields -> addWidget (_rangeButton);

	_rangeError -> setWordWrap (true);
	_rangeError -> hide ();

	QVBoxLayout* parameters = new QVBoxLayout (_rangePanel);
	parameters -> setContentsMargins (0, 0, 0, 0);
	parameters -> addLayout (fields);
	parameters -> addWidget (_rangeError);
	_rangePanel -> hide ();

	QDialogButtonBox* buttons = new QDialogButtonBox (QDialogButtonBox::Close, this);
	buttons -> addButton (_refreshButton, QDialogButtonBox::ActionRole);
	_refreshButton -> setAutoDefault (false);
	buttons -> button (QDialogButtonBox::Close) -> setAutoDefault (false);
	connect (_refreshButton, &QPushButton::clicked, this, &ResultWindow::refresh);
	connect (buttons, &QDialogButtonBox::rejected, this, &QDialog::close);

	QVBoxLayout* layout = new QVBoxLayout (this);
	layout -> addWidget (_rangePanel);
	layout -> addWidget (_output);
	layout -> addWidget (buttons);
	resize (600, 400);
}

// ---
void MCHEmul::QtMainWindow::ResultWindow::setComputer (MCHEmul::Computer* computer)
{
	_computer = computer;
	_rangeMode = RangeMode::_NONE;
	_rangePanel -> hide ();

	hide ();
}

// ---
void MCHEmul::QtMainWindow::ResultWindow::showQuery (const QString& title, const std::string& command)
{
	_rangeMode = RangeMode::_NONE;
	_rangePanel -> hide ();
	_refreshButton -> show ();
	_command = command;
	refresh ();
	presentResult (title);
}

// ---
bool MCHEmul::QtMainWindow::ResultWindow::executeAction (const std::string& commandText)
{
	if (_computer == nullptr)
		return (false);

	// Reuse the machine's command builder without updating the result viewer.
	MCHEmul::Command* command = commandBuilder () -> command (commandText);
	MCHEmul::InfoStructure result;

	return (command != nullptr && command -> execute (this, _computer, result));
}

// ---
bool MCHEmul::QtMainWindow::ResultWindow::executeAction
	(const std::string& commandName, const MCHEmul::Attributes& parameters, MCHEmul::InfoStructure& result)
{
	if (_computer == nullptr)
		return (false);

	MCHEmul::Command* command = commandBuilder () -> command (commandName);
	if (command == nullptr)
		return (false);

	// Positional parameters preserve the filename exactly, including spaces and case.
	command -> setParameters (parameters);

	return (command -> execute (this, _computer, result));
}

// ---
void MCHEmul::QtMainWindow::ResultWindow::showRange (RangeMode mode)
{
	if (_computer == nullptr || _computer -> cpu () == nullptr)
		return;

	// Switching inspectors resets the form. Hiding the viewer keeps the current range.
	const bool opening = _rangeMode != mode;
	const bool memory = mode == RangeMode::_MEMORY;
	if (opening)
	{
		const MCHEmul::CPU& cpu = *_computer -> cpu ();
		const MCHEmul::CPUArchitecture& architecture = cpu.architecture ();
		const int width = (int) (architecture.numberBytes () * 2);
		const unsigned int last = architecture.longestAddressPossible ().value ();
		const unsigned int start = qMin (cpu.programCounter ().asAddress ().value (), last);
		const unsigned int end = start + qMin (63u, last - start);

		_rangeAddress -> setText (QStringLiteral ("$") +
			QString::number (start, 16).toUpper ().rightJustified (width, '0'));
		_rangeCount -> setText (QStringLiteral ("64"));
		_rangeEnd -> setText (QStringLiteral ("$") +
			QString::number (end, 16).toUpper ().rightJustified (width, '0'));
		_rangeLimit -> setCurrentIndex (0);
		_rangeError -> hide ();
		_output -> clear ();
	}

	_rangeMode = mode;
	_rangeLimit -> setVisible (memory);
	_rangeCountLabel -> setVisible (!memory);
	_rangeButton -> setText (memory ? tr ("Inspect") : tr ("Decompile"));
	_rangePanel -> show ();
	_refreshButton -> hide ();
	presentResult (memory ? tr ("Inspect Memory") : tr ("Decompile"));

	if (opening)
	{
		_rangeAddress -> setFocus ();
		_rangeAddress -> selectAll ();
	}
}

// ---
void MCHEmul::QtMainWindow::ResultWindow::presentResult (const QString& title)
{
	setWindowTitle (title);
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
void MCHEmul::QtMainWindow::ResultWindow::refreshRange ()
{
	if (_rangeMode == RangeMode::_NONE || _computer == nullptr || _computer -> cpu () == nullptr)
		return;

	const MCHEmul::CPUArchitecture& architecture = _computer -> cpu () -> architecture ();
	const unsigned int last = architecture.longestAddressPossible ().value ();

	bool startOk = false;
	const unsigned int start =
		_window.hexadecimalDigits (_rangeAddress -> text ()).toUInt (&startOk, 16);
	if (!startOk || start > last)
	{
		showRangeError (tr ("Enter a hexadecimal start address within CPU memory."));

		return;
	}

	bool limitOk = false;
	if (_rangeMode == RangeMode::_MEMORY && _rangeLimit -> currentData ().toBool ())
	{
		const unsigned int end =
			_window.hexadecimalDigits (_rangeEnd -> text ()).toUInt (&limitOk, 16);
		if (!limitOk || end < start || end > last)
		{
			showRangeError (tr ("Enter a hexadecimal end address within CPU memory, at or after the start address."));

			return;
		}

		displayMemory (start, end, (int) (architecture.numberBytes () * 2));

		return;
	}

	const unsigned int count = _rangeCount -> text ().trimmed ().toUInt (&limitOk, 10);
	if (!limitOk || count == 0 || count - 1 > last - start)
	{
		showRangeError (tr ("Enter a positive byte count that fits in CPU memory."));

		return;
	}

	if (_rangeMode == RangeMode::_MEMORY)
	{
		displayMemory (start, start + (count - 1), (int) (architecture.numberBytes () * 2));

		return;
	}

	const MCHEmul::InfoStructure result = MCHEmul::Assembler::ByteCode::decompileMemory
		(*_computer, MCHEmul::Address (architecture.numberBytes (), start), count);
	const std::string error = result.attribute ("ERROR");
	if (error != "no errors")
	{
		showRangeError (error.empty ()
			? tr ("Could not decompile the selected range.") : QString::fromStdString (error));

		return;
	}

	_rangeError -> hide ();
	const std::string text = MCHEmul::removeAll0 (MCHEmul::FormatterBuilder::instance () ->
		formatter ("CDECOMPILE") -> format (result));
	_output -> setPlainText (text.empty () ? tr ("No results.") : QString::fromStdString (text));
}

// ---
void MCHEmul::QtMainWindow::ResultWindow::displayMemory
	(unsigned int start, unsigned int end, int width)
{
	const QString first = QString::number (start, 16).toUpper ().rightJustified (width, '0');
	const QString last = QString::number (end, 16).toUpper ().rightJustified (width, '0');
	MCHEmul::InfoStructure result;
	// Pass both full-width addresses so the command can cross a page boundary.
	if (!executeAction ("MEMORY",
		{ { "00", (QStringLiteral ("$") + first).toStdString () },
		  { "01", (QStringLiteral ("$") + last).toStdString () } }, result))
	{
		showRangeError (tr ("Could not read the selected memory range."));

		return;
	}

	const QRegularExpression separators (QStringLiteral ("[,\\s]+"));
	const QStringList bytes = QString::fromStdString (result.attribute ("BYTES"))
		.toUpper ().split (separators, Qt::SkipEmptyParts);
	const unsigned long long expected = (unsigned long long) (end) - start + 1;
	if ((unsigned long long) (bytes.size ()) != expected)
	{
		showRangeError (tr ("The memory command returned an incomplete range."));

		return;
	}

	QStringList lines;
	for (qsizetype offset = 0; offset < bytes.size (); offset += 16)
	{
		const QString address = QString::number (start + (unsigned int) (offset), 16)
			.toUpper ().rightJustified (width, '0');
		lines.append (QStringLiteral ("$") + address + QStringLiteral ("  ") +
			bytes.mid (offset, 16).join (' '));
	}

	_rangeError -> hide ();
	_output -> setPlainText (lines.join ('\n'));
}

// ---
void MCHEmul::QtMainWindow::ResultWindow::showRangeError (const QString& message)
{
	_rangeError -> setText (message);
	_rangeError -> show ();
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
MCHEmul::QtMainWindow::BreakpointsWindow::BreakpointsWindow (QtMainWindow& window)
	: QDialog (&window),
	  _window (window),
	  _breakpoints (new QListWidget (this)),
	  _address (new QLineEdit (this)),
	  _remove (new QPushButton (tr ("Remove"), this)),
	  _status (new QLabel (this))
{
	setWindowTitle (tr ("Breakpoints"));
	setAttribute (Qt::WA_DeleteOnClose);
	resize (400, 320);

	_breakpoints -> setSortingEnabled (true);
	_remove -> setEnabled (false);
	_status -> setWordWrap (true);

	QLabel* addressLabel = new QLabel (tr ("&Address"), this);
	addressLabel -> setBuddy (_address);
	QPushButton* add = new QPushButton (tr ("Add"), this);
	QPushButton* reload = new QPushButton (tr ("Refresh"), this);
	QPushButton* close = new QPushButton (tr ("Close"), this);

	// Enter in the address field is handled by the field itself.
	for (QPushButton* button : { add, _remove, reload, close })
		button -> setAutoDefault (false);

	QHBoxLayout* entry = new QHBoxLayout;
	entry -> addWidget (addressLabel);
	entry -> addWidget (_address);
	entry -> addWidget (add);

	QHBoxLayout* buttons = new QHBoxLayout;
	buttons -> addWidget (_remove);
	buttons -> addWidget (reload);
	buttons -> addStretch ();
	buttons -> addWidget (close);

	QVBoxLayout* layout = new QVBoxLayout (this);
	layout -> addWidget (_breakpoints);
	layout -> addLayout (entry);
	layout -> addWidget (_status);
	layout -> addLayout (buttons);

	connect (add, &QPushButton::clicked, this, &BreakpointsWindow::addBreakpoint);
	connect (_address, &QLineEdit::returnPressed, this, &BreakpointsWindow::addBreakpoint);
	connect (_remove, &QPushButton::clicked, this, &BreakpointsWindow::removeBreakpoint);
	connect (reload, &QPushButton::clicked, this, [this] () { refresh (); });
	connect (close, &QPushButton::clicked, this, &QDialog::reject);
	connect (_breakpoints, &QListWidget::currentItemChanged, this,
		[this] (QListWidgetItem* item, QListWidgetItem*)
			{ _remove -> setEnabled (item != nullptr); });

	_address -> setFocus ();
}

// ---
void MCHEmul::QtMainWindow::BreakpointsWindow::refresh (const QString& selection)
{
	const QString selected = !selection.isEmpty () ? selection :
		(_breakpoints -> currentItem () == nullptr
			? QString () : _breakpoints -> currentItem () -> text ());

	_status -> clear ();
	_breakpoints -> clear ();

	const MCHEmul::Computer* machine = _window.computer ();
	MCHEmul::InfoStructure result;
	if (machine == nullptr || machine -> cpu () == nullptr ||
		!_window._resultWindow -> executeAction ("BREAKS", { }, result))
	{
		_status -> setText (tr ("Could not read the breakpoints."));
		return;
	}

	// Equal-width hexadecimal strings sort in address order.
	const int width = (int) (machine -> cpu () -> architecture ().numberBytes () * 2);
	const QStringList entries = QString::fromStdString (result.attribute ("BREAKPOINTS"))
		.split (',', Qt::SkipEmptyParts);
	for (const QString& entry : entries)
		_breakpoints -> addItem (QStringLiteral ("$") +
			_window.hexadecimalDigits (entry).rightJustified (width, '0'));

	const auto matches = _breakpoints -> findItems (selected, Qt::MatchExactly);
	if (!matches.isEmpty ())
		_breakpoints -> setCurrentItem (matches.first ());
}

// ---
void MCHEmul::QtMainWindow::BreakpointsWindow::addBreakpoint ()
{
	const MCHEmul::Computer* machine = _window.computer ();
	if (machine == nullptr || machine -> cpu () == nullptr)
		return;

	const auto& architecture = machine -> cpu () -> architecture ();
	const QString digits = _window.hexadecimalDigits (_address -> text ());
	bool valid = false;
	const unsigned int value = digits.toUInt (&valid, 16);
	if (!valid || value > architecture.longestAddressPossible ().value ())
	{
		_status -> setText (tr ("Enter a hexadecimal address within CPU memory."));
		_address -> setFocus ();
		_address -> selectAll ();
		return;
	}

	const QString address = QStringLiteral ("$") +
		digits.rightJustified ((int) (architecture.numberBytes () * 2), '0');
	const unsigned int action = machine -> action
		(MCHEmul::Address (architecture.numberBytes (), value));

	if (action == MCHEmul::Computer::_ACTIONSTOP)
	{
		refresh (address);
		_address -> clear ();
		return;
	}

	// SETBREAK would replace any existing action at this address.
	if (action != MCHEmul::Computer::_ACTIONNOTHING)
	{
		_status -> setText (tr ("A different debugger action is already set at %1.").arg (address));
		return;
	}

	if (changeBreakpoint ("SETBREAK", address, "No errors. Breakpoint set"))
		_address -> clear ();
}

// ---
void MCHEmul::QtMainWindow::BreakpointsWindow::removeBreakpoint ()
{
	const QListWidgetItem* item = _breakpoints -> currentItem ();
	if (item == nullptr)
		return;

	const QString address = item -> text ();
	changeBreakpoint ("REMOVEBREAK", address, "No errors. Breakpoint removed");
}

// ---
bool MCHEmul::QtMainWindow::BreakpointsWindow::changeBreakpoint
	(const std::string& command, const QString& address, const std::string& successMessage)
{
	MCHEmul::InfoStructure result;
	const bool executed = _window._resultWindow -> executeAction
		(command, { { "00", address.toStdString () } }, result);
	const std::string message = result.attribute ("ERROR");
	if (!executed || message != successMessage)
	{
		_status -> setText (!executed || message.empty ()
			? tr ("Could not update the breakpoint at %1.").arg (address)
			: QString::fromStdString (message));
		return (false);
	}

	refresh (address);
	return (true);
}

// ---
MCHEmul::QtMainWindow::HooksWindow::HooksWindow (QtMainWindow& window)
	: QDialog (&window),
	  _window (window),
	  _hooks (new QTreeWidget (this)),
	  _id (new QSpinBox (this)),
	  _start (new QLineEdit (this)),
	  _end (new QLineEdit (this)),
	  _remove (new QPushButton (tr ("Remove"), this)),
	  _status (new QLabel (this))
{
	setWindowTitle (tr ("Hooks"));
	setAttribute (Qt::WA_DeleteOnClose);
	resize (600, 360);

	_hooks -> setRootIsDecorated (false);
	_hooks -> setHeaderLabels ({ tr ("ID"), tr ("Type"), tr ("Description") });
	_hooks -> header () -> setSectionResizeMode (0, QHeaderView::ResizeToContents);
	_hooks -> header () -> setSectionResizeMode (1, QHeaderView::ResizeToContents);
	_id -> setRange (0, INT_MAX);
	_remove -> setEnabled (false);
	_status -> setWordWrap (true);

	QFormLayout* form = new QFormLayout;
	form -> addRow (tr ("Type"), new QLabel (tr ("Memory access"), this));
	form -> addRow (tr ("ID"), _id);
	form -> addRow (tr ("Start address"), _start);
	form -> addRow (tr ("End address (optional)"), _end);

	QDialogButtonBox* buttons = new QDialogButtonBox (QDialogButtonBox::Close, this);
	QPushButton* add = buttons -> addButton (tr ("Add"), QDialogButtonBox::ActionRole);
	QPushButton* reload = buttons -> addButton (tr ("Refresh"), QDialogButtonBox::ActionRole);
	buttons -> addButton (_remove, QDialogButtonBox::ActionRole);

	QVBoxLayout* layout = new QVBoxLayout (this);
	layout -> addWidget (_hooks);
	layout -> addLayout (form);
	layout -> addWidget (_status);
	layout -> addWidget (buttons);

	connect (_hooks, &QTreeWidget::currentItemChanged, this,
		[this] (QTreeWidgetItem* item, QTreeWidgetItem*)
			{ _remove -> setEnabled (item != nullptr); });
	connect (add, &QPushButton::clicked, this, &HooksWindow::addHook);
	connect (_remove, &QPushButton::clicked, this, &HooksWindow::removeHook);
	connect (reload, &QPushButton::clicked, this, [this] () { refresh (); });
	connect (buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	suggestId ();
	_start -> setFocus ();
}

// ---
bool MCHEmul::QtMainWindow::HooksWindow::refresh (const QString& selection)
{
	const QString selected = selection.isEmpty () && _hooks -> currentItem () != nullptr
		? _hooks -> currentItem () -> text (0) : selection;

	_hooks -> clear ();
	_remove -> setEnabled (false);
	_status -> clear ();

	MCHEmul::InfoStructure result;
	if (!_window._resultWindow -> executeAction ("HOOKS", { }, result))
	{
		_status -> setText (tr ("Could not read the hooks."));
		return (false);
	}

	const MCHEmul::InfoStructure hooks = result.infoStructure ("HOOKSPOOL").infoStructure ("Hooks");
	for (const auto& entry : hooks.infoStructures ())
	{
		const auto& hook = entry.second;
		const QString id = QString::fromStdString (hook.attribute ("ID"));
		const QString type = QString::fromStdString (hook.attribute ("TYPE"));

		QTreeWidgetItem* row = new QTreeWidgetItem (_hooks);
		row -> setText (0, id);
		row -> setText (1, type == QStringLiteral ("0") ? tr ("Memory access") : type);
		row -> setText (2, QString::fromStdString (hook.attribute ("INFO")));
		row -> setData (0, Qt::UserRole, id.toUInt ());

		if (id == selected)
			_hooks -> setCurrentItem (row);
	}

	return (true);
}

// ---
void MCHEmul::QtMainWindow::HooksWindow::suggestId ()
{
	const MCHEmul::Computer* machine = _window.computer ();
	if (machine == nullptr)
		return;

	const MCHEmul::ComputerHooksPool* pool = machine -> hooksPool ();
	int id = 1;
	while (id < INT_MAX && pool -> existsHook ((unsigned int) (id)))
		id++;

	_id -> setValue (id);
}

// ---
void MCHEmul::QtMainWindow::HooksWindow::addHook ()
{
	const MCHEmul::Computer* machine = _window.computer ();
	if (machine == nullptr || machine -> cpu () == nullptr)
		return;

	const unsigned int id = (unsigned int) (_id -> value ());
	if (machine -> hooksPool () -> existsHook (id))
	{
		_status -> setText (tr ("Hook ID %1 is already in use.").arg (id));
		_id -> setFocus ();
		_id -> selectAll ();
		return;
	}

	const auto& architecture = machine -> cpu () -> architecture ();
	const unsigned int maximum = architecture.longestAddressPossible ().value ();
	const int width = (int) (architecture.numberBytes () * 2);
	const QString firstDigits = _window.hexadecimalDigits (_start -> text ());
	const bool hasEnd = !_end -> text ().trimmed ().isEmpty ();
	const QString lastDigits = hasEnd ? _window.hexadecimalDigits (_end -> text ()) : firstDigits;

	bool firstOk = false, lastOk = false;
	const unsigned int first = firstDigits.toUInt (&firstOk, 16);
	const unsigned int last = lastDigits.toUInt (&lastOk, 16);
	if (!firstOk || !lastOk || first > last || last > maximum)
	{
		_status -> setText (tr ("Enter a hexadecimal address or range within CPU memory."));
		return;
	}

	MCHEmul::Attributes parameters {
		{ "00", std::to_string (id) },
		{ "01", std::to_string (MCHEmul::ComputerMemoryAccessHook::_TYPE) },
		{ "02", (QStringLiteral ("$") + firstDigits.rightJustified (width, '0')).toStdString () } };
	if (hasEnd)
		parameters ["03"] = (QStringLiteral ("$") + lastDigits.rightJustified (width, '0')).toStdString ();

	MCHEmul::InfoStructure result;
	const bool executed = _window._resultWindow -> executeAction ("SETHOOK", parameters, result);
	const QString message = QString::fromStdString (result.attribute ("ERROR"));
	if (!executed || !message.startsWith (QStringLiteral ("No errors.")))
	{
		_status -> setText (message.isEmpty () ? tr ("Could not add the hook.") : message);
		return;
	}

	if (refresh (QString::number (id)))
	{
		suggestId ();
		_status -> setText (tr ("Hook %1 added.").arg (id));
	}
}

// ---
void MCHEmul::QtMainWindow::HooksWindow::removeHook ()
{
	const QTreeWidgetItem* row = _hooks -> currentItem ();
	if (row == nullptr)
		return;

	// REMOVEHOOK reads a signed decimal before converting it to the pool's unsigned ID.
	const unsigned int id = row -> data (0, Qt::UserRole).toUInt ();
	const qint64 commandId = id <= INT_MAX
		? (qint64) (id) : (qint64) (id) - (qint64) (UINT_MAX) - 1;

	MCHEmul::InfoStructure result;
	const bool executed = _window._resultWindow -> executeAction
		("REMOVEHOOK", { { "00", std::to_string (commandId) } }, result);
	const QString message = QString::fromStdString (result.attribute ("ERROR"));
	if (!executed || message != QStringLiteral ("No errors. Hook deleted"))
	{
		_status -> setText (message.isEmpty () ? tr ("Could not remove the hook.") : message);
		return;
	}

	if (refresh ())
		_status -> setText (tr ("Hook %1 removed.").arg (id));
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
MCHEmul::QtMainWindow::PeripheralFileDialog::PeripheralFileDialog
	(QtMainWindow& window, MCHEmul::Emulator& emulator, Mode mode)
	: QDialog (&window),
	  _window (window),
	  _emulator (emulator),
	  _mode (mode),
	  _peripherals (new QComboBox (this)),
	  _file (new QLineEdit (this)),
	  _browse (new QPushButton (tr ("Browse..."), this)),
	  _apply (nullptr),
	  _status (new QLabel (this))
{
	setWindowTitle (_mode == Mode::_LOAD ? tr ("Load File") : tr ("Save As"));
	setAttribute (Qt::WA_DeleteOnClose);
	setAttribute (Qt::WA_QuitOnClose, false);
	_file -> setReadOnly (true);
	_status -> setWordWrap (true);

	for (const auto& peripheral : _emulator.computer () -> peripherals ())
	{
		const PeripheralFileOptions options = _window.peripheralFileOptions (*peripheral.second);
		if (_mode == Mode::_LOAD)
		{
			if (!options._loadFormats.empty ())
				_peripherals -> addItem (options._label, peripheral.first);
		}
		else if (!_window.savePattern (*peripheral.second).isEmpty ())
		{
			const auto* file = _emulator.mountedFile (peripheral.first);
			_peripherals -> addItem (tr ("%1 (%2)").arg (options._label,
				QFileInfo (QFile::decodeName (file -> _fileName.c_str ())).fileName ()),
				peripheral.first);
		}
	}

	QHBoxLayout* fileRow = new QHBoxLayout;
	fileRow -> addWidget (_file);
	fileRow -> addWidget (_browse);

	QFormLayout* form = new QFormLayout;
	form -> addRow (tr ("Peripheral"), _peripherals);
	form -> addRow (tr ("File"), fileRow);

	QDialogButtonBox* buttons = new QDialogButtonBox (QDialogButtonBox::Cancel, this);
	_apply = buttons -> addButton (_mode == Mode::_LOAD ? tr ("Load") : tr ("Save"),
		QDialogButtonBox::AcceptRole);
	connect (buttons, &QDialogButtonBox::accepted, this, &PeripheralFileDialog::accept);
	connect (buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
	connect (_browse, &QPushButton::clicked, this, &PeripheralFileDialog::browse);
	connect (_peripherals, QOverload <int>::of (&QComboBox::currentIndexChanged),
		this, &PeripheralFileDialog::updateSelection);

	QVBoxLayout* layout = new QVBoxLayout (this);
	layout -> addLayout (form);
	layout -> addWidget (_status);
	layout -> addWidget (buttons);
	updateSelection ();
}

// ---
void MCHEmul::QtMainWindow::PeripheralFileDialog::accept ()
{
	const MCHEmul::IOPeripheral* peripheral = selectedPeripheral ();
	if (peripheral == nullptr)
	{
		_status -> setText (tr ("The selected peripheral is no longer connected."));

		return;
	}

	if (_mode == Mode::_SAVE_AS)
	{
		saveSelectedFile (*peripheral);
		return;
	}

	const QFileInfo file (_file -> text ());
	if (!file.isFile () || !file.isReadable ())
	{
		_status -> setText (tr ("Select a readable file."));

		return;
	}

	const std::string path = QFile::encodeName (file.absoluteFilePath ()).toStdString ();
	const MCHEmul::FileData* data = _emulator.fileIO () -> readFile (path,
		_emulator.computer () -> cpu () -> architecture ().bigEndian ());
	if (data == nullptr)
	{
		_status -> setText (tr ("The emulator could not read this file."));

		return;
	}

	// Browsing filters by name. Check what FileIO actually decoded before asking
	// the peripheral to replace its current media. The mount reuses the cached data.
	const PeripheralFileOptions options = _window.peripheralFileOptions (*peripheral);
	const std::type_index type (typeid (*data));
	const auto format = std::find_if (options._loadFormats.begin (), options._loadFormats.end (),
		[&type] (const PeripheralFileFormat& candidate) { return (candidate._type == type); });
	if (format == options._loadFormats.end ())
	{
		_status -> setText (tr ("The selected peripheral does not accept this file format."));

		return;
	}

	if (_emulator.connectDataToPeripheral (path, peripheral -> id ()) == nullptr)
	{
		_status -> setText (tr ("The peripheral could not load this file."));

		return;
	}

	QDialog::accept ();
}

// ---
const MCHEmul::IOPeripheral* MCHEmul::QtMainWindow::PeripheralFileDialog::selectedPeripheral () const
{
	if (_window._emulator != &_emulator || _peripherals -> currentIndex () < 0)
		return (nullptr);

	return (_emulator.computer () -> peripheral (_peripherals -> currentData ().toInt ()));
}

// ---
void MCHEmul::QtMainWindow::PeripheralFileDialog::browse ()
{
	const MCHEmul::IOPeripheral* peripheral = selectedPeripheral ();
	if (peripheral == nullptr)
	{
		_status -> setText (tr ("The selected peripheral is no longer connected."));

		return;
	}

	if (_mode == Mode::_SAVE_AS)
	{
		browseSaveFile (*peripheral);
		return;
	}

	const PeripheralFileOptions options = _window.peripheralFileOptions (*peripheral);
	if (options._loadFormats.empty ())
	{
		_status -> setText (tr ("The selected peripheral does not accept files."));

		return;
	}

	QStringList patterns;
	for (const PeripheralFileFormat& format : options._loadFormats)
		patterns << format._pattern;

	QFileDialog* browser = new QFileDialog (this, tr ("Select File"));
	browser -> setAttribute (Qt::WA_DeleteOnClose);
	browser -> setFileMode (QFileDialog::ExistingFile);
	browser -> setAcceptMode (QFileDialog::AcceptOpen);
	browser -> setNameFilter (tr ("Compatible files (%1)").arg (patterns.join (' ')));
	connect (browser, &QFileDialog::fileSelected, this, [this] (const QString& path)
		{
			_file -> setText (path);
			_apply -> setEnabled (!path.isEmpty ());
			_status -> clear ();
		});
	browser -> open ();
}

// ---
void MCHEmul::QtMainWindow::PeripheralFileDialog::browseSaveFile
	(const MCHEmul::IOPeripheral& peripheral)
{
	const QString pattern = _window.savePattern (peripheral);
	if (pattern.isEmpty ())
	{
		_status -> setText (tr ("The selected peripheral has no file that can be saved."));
		return;
	}

	const QFileInfo source (QFile::decodeName
		(_emulator.mountedFile (peripheral.id ()) -> _fileName.c_str ()));
	const QString suffix = pattern.mid (2); // Save formats use one pattern such as "*.d64".

	QFileDialog* browser = new QFileDialog (this, tr ("Save As"));
	browser -> setAttribute (Qt::WA_DeleteOnClose);
	browser -> setAcceptMode (QFileDialog::AcceptSave);
	browser -> setFileMode (QFileDialog::AnyFile);
	browser -> setNameFilter (tr ("Compatible files (%1)").arg (pattern));
	browser -> setDefaultSuffix (suffix);
	browser -> setOption (QFileDialog::DontConfirmOverwrite);
	browser -> setDirectory (source.absolutePath ());
	browser -> selectFile (source.completeBaseName () + QStringLiteral ("-copy.") + suffix);
	connect (browser, &QFileDialog::fileSelected, this, [this] (const QString& path)
		{
			_file -> setText (path);
			_apply -> setEnabled (!path.isEmpty ());
			_status -> clear ();
		});
	browser -> open ();
}

// ---
void MCHEmul::QtMainWindow::PeripheralFileDialog::saveSelectedFile
	(const MCHEmul::IOPeripheral& peripheral)
{
	const int id = peripheral.id ();
	const QString pattern = _window.savePattern (peripheral);
	if (pattern.isEmpty ())
	{
		_status -> setText (tr ("The selected peripheral has no file that can be saved."));
		return;
	}

	if (_file -> text ().isEmpty ())
	{
		_status -> setText (tr ("Select an output file."));
		return;
	}

	const QString suffix = pattern.mid (2);
	const QFileInfo file (_file -> text ());
	if (file.suffix ().compare (suffix, Qt::CaseInsensitive) != 0 || file.isDir ())
	{
		_status -> setText (tr ("Select an output file with the .%1 extension.").arg (suffix));
		return;
	}

	const MCHEmul::Emulator::MountedFile mounted = *_emulator.mountedFile (id);
	const QPointer <PeripheralFileDialog> dialog (this);
	if (file.exists () &&
		QMessageBox::question (this, tr ("Save As"), tr ("Replace %1?").arg (file.fileName ()),
			QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
		return;

	// The confirmation can process events that replace the emulator or the mounted file.
	if (dialog == nullptr)
		return;

	const auto* current = _window._emulator == &_emulator ? _emulator.mountedFile (id) : nullptr;
	if (current == nullptr || current -> _fileName != mounted._fileName ||
		current -> _type != mounted._type)
	{
		_status -> setText (tr ("The file loaded in the selected peripheral has changed."));
		return;
	}

	if (!_emulator.saveDataFromPeripheral
		(QFile::encodeName (file.absoluteFilePath ()).toStdString (), id))
	{
		_status -> setText (tr ("The emulator could not save this file."));
		return;
	}

	QDialog::accept ();
}

// ---
void MCHEmul::QtMainWindow::PeripheralFileDialog::updateSelection ()
{
	_file -> clear ();
	_apply -> setEnabled (false);
	_browse -> setEnabled (selectedPeripheral () != nullptr);
	_status -> setText (_peripherals -> count () == 0
		? (_mode == Mode::_LOAD
			? tr ("Connect a peripheral that accepts files using File > Connect.")
			: tr ("Load a file into a peripheral that supports saving."))
		: QString ());
}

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
			_printers -> addItem (tr ("%1 (IEC %2)")
				.arg (printer._description).arg (printer._deviceNumber), printer._id);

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
	_source -> setRange (INT_MIN, INT_MAX);
	_destination -> setRange (INT_MIN, INT_MAX);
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
				_source -> setValue (item -> data (0, Qt::UserRole).toInt ());
				_destination -> setValue (item -> data (2, Qt::UserRole).toInt ());
			}
		});
	connect (apply, &QPushButton::clicked, this, &JoystickAssignmentWindow::applyAssignment);
	connect (reload, &QPushButton::clicked, this, [this] () { refresh (); });
	connect (buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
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
		row -> setText (2, assignment == assignments.end ()
			? tr ("Default (%1)").arg (source) : QString::number (destination));
		row -> setData (0, Qt::UserRole, source);
		row -> setData (2, Qt::UserRole, destination);

		if (source == _source -> value ())
			_joysticks -> setCurrentItem (row);
	}

	if (sources.empty ())
		_status -> setText (tr ("No joysticks detected. You can enter an assignment below."));

	return (true);
}

// ---
void MCHEmul::QtMainWindow::JoystickAssignmentWindow::applyAssignment ()
{
	const int source = _source -> value ();
	const int destination = _destination -> value ();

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

	if (refresh ())
		_status -> setText (source == destination
			? tr ("Joystick %1 uses its default assignment.").arg (source)
			: tr ("Joystick %1 assigned to %2.").arg (source).arg (destination));
}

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
	  _breakpointsWindow (),
	  _hooksWindow (),
	  _printersWindow (),
	  _joystickAssignmentWindow (),
	  _pressedKeys (),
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
void MCHEmul::QtMainWindow::connectPeripheral ()
{
	if (_emulator == nullptr || _peripheralSelector != nullptr)
		return;

	_peripheralSelector = new PeripheralSelector (*this, *_emulator);
	connect (_peripheralSelector.data (), &QDialog::finished, this,
		[this] ()
			{ if (_printersWindow != nullptr) _printersWindow -> refresh (); });
	connect (_peripheralSelector.data (), &QDialog::finished,
		this, &QtMainWindow::updateSaveAsAction);
	_peripheralSelector -> open ();
}

// ---
void MCHEmul::QtMainWindow::loadFile ()
{
	if (_emulator == nullptr || _fileDialog != nullptr)
		return;

	_fileDialog = new PeripheralFileDialog (*this, *_emulator, PeripheralFileDialog::Mode::_LOAD);
	connect (_fileDialog.data (), &QDialog::finished, this, &QtMainWindow::updateSaveAsAction);
	_fileDialog -> open ();
}

// ---
void MCHEmul::QtMainWindow::saveFileAs ()
{
	updateSaveAsAction ();
	if (!_saveAsAction -> isEnabled () || _fileDialog != nullptr)
		return;

	_fileDialog = new PeripheralFileDialog (*this, *_emulator, PeripheralFileDialog::Mode::_SAVE_AS);
	_fileDialog -> open ();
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
void MCHEmul::QtMainWindow::configureGrid ()
{
	const MCHEmul::Computer* machine = computer ();
	const MCHEmul::Screen* screen = (machine == nullptr) ? nullptr : machine -> screen ();

	// QAction toggles before emitting triggered. Keep the check tied to the screen.
	updateGridAction ();
	if (screen == nullptr)
		return;

	const QString title = tr ("Grid");
	if (screen -> drawGrid ())
	{
		// GRIDOFF clears the screen's color, so keep it for the next activation.
		_preferredGridColor = screen -> gridColor ();
		if (!_resultWindow -> executeAction ("GRIDOFF"))
			QMessageBox::warning (this, title, tr ("Could not turn off the grid."));

		updateGridAction ();

		return;
	}

	QDialog dialog (this);
	dialog.setWindowTitle (title);

	QComboBox* colors = new QComboBox (&dialog);
	fillGridColors (*colors);
	if (colors -> count () == 0)
		return;

	const int preferred = colors -> findData (_preferredGridColor);
	colors -> setCurrentIndex (preferred < 0 ? 0 : preferred);

	QFormLayout* form = new QFormLayout;
	form -> addRow (tr ("Color"), colors);
	QCheckBox* extraOption = addGridOption (*form);

	QDialogButtonBox* buttons = new QDialogButtonBox
		(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
	connect (buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
	connect (buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

	QVBoxLayout* layout = new QVBoxLayout (&dialog);
	layout -> addLayout (form);
	layout -> addWidget (buttons);

	if (dialog.exec () == QDialog::Accepted && computer () == machine)
	{
		const unsigned int color = colors -> currentData ().toUInt ();
		std::string command = "GRIDON " + std::to_string (color);
		// The C64 interprets the presence of the parameter as enabling diagnostics.
		if (extraOption != nullptr && extraOption -> isChecked ())
			command += " 1";

		if (_resultWindow -> executeAction (command))
			_preferredGridColor = color;
		else
			QMessageBox::warning (this, title, tr ("Could not turn on the grid."));
	}

	updateGridAction ();
}

// ---
void MCHEmul::QtMainWindow::saveScreenshot ()
{
	const MCHEmul::Computer* machine = computer ();
	const MCHEmul::Screen* screen = (machine == nullptr) ? nullptr : machine -> screen ();
	if (screen == nullptr)
		return;

	const QString title = tr ("Save Screenshot");

	// Snapshot now, so the file dialog can stay open while the emulator keeps running.
	SDL_Surface* surface = screen -> capturePicture ();
	if (surface == nullptr)
	{
		QMessageBox::warning (this, title, tr ("The emulator screen could not be captured."));

		return;
	}

	const QImage image = QImage (static_cast <const unsigned char*> (surface -> pixels),
		surface -> w, surface -> h, surface -> pitch, QImage::Format_RGB32).copy ();
#if MCHEMUL_SDL_VERSION == 2
	SDL_FreeSurface (surface);
#elif MCHEMUL_SDL_VERSION == 3
	SDL_DestroySurface (surface);
#endif
	if (image.isNull ())
	{
		QMessageBox::warning (this, title, tr ("The emulator screen could not be captured."));

		return;
	}

	const QString png = tr ("PNG image (*.png)");
	const QString bmp = tr ("Bitmap image (*.bmp)");
	QFileDialog dialog (this, title);
	// The Qt dialog applies the selected suffix before checking whether the file exists.
	dialog.setOption (QFileDialog::DontUseNativeDialog);
	dialog.setAcceptMode (QFileDialog::AcceptSave);
	dialog.setNameFilters ({ png, bmp });
	dialog.selectNameFilter (png);
	dialog.setDefaultSuffix ("png");
	connect (&dialog, &QFileDialog::filterSelected, &dialog, [&dialog, &bmp] (const QString& filter)
		{ dialog.setDefaultSuffix (filter == bmp ? "bmp" : "png"); });
	dialog.selectFile (tr ("Screenshot"));

	while (dialog.exec () == QDialog::Accepted)
	{
		const QString fileName = dialog.selectedFiles ().front ();
		const QByteArray format = dialog.selectedNameFilter () == bmp ? "bmp" : "png";
		if (QFileInfo (fileName).suffix ().compare (QString::fromLatin1 (format), Qt::CaseInsensitive) != 0)
		{
			QMessageBox::warning (this, title,
				tr ("Use the .%1 extension for the selected format.").arg (QString::fromLatin1 (format)));

			continue;
		}

		// Preserve an existing file if encoding or writing fails after overwrite confirmation.
		QSaveFile file (fileName);
		if (file.open (QIODevice::WriteOnly) && image.save (&file, format.constData ()) && file.commit ())
			return;

		QMessageBox::warning (this, title, tr ("Could not save the image to %1.").arg (fileName));
	}
}

// ---
void MCHEmul::QtMainWindow::fillGridColors (QComboBox& colors) const
{
	for (unsigned int i = 0; i < 16; i++)
		colors.addItem (QString::number (i), i);
}

// ---
void MCHEmul::QtMainWindow::editCPURegister ()
{
	const MCHEmul::CPU* processor = stoppedCPU ();
	if (processor == nullptr || processor -> internalRegisters ().empty ())
		return;

	const QString title = tr ("Edit Register");
	QDialog dialog (this);
	dialog.setWindowTitle (title);

	QComboBox* registers = new QComboBox (&dialog);
	for (const MCHEmul::Register& reg : processor -> internalRegisters ())
		registers -> addItem (QString::fromStdString (reg.name ()));

	QLineEdit* value = new QLineEdit (&dialog);
	QLabel* range = new QLabel (&dialog);
	QFormLayout* form = new QFormLayout (&dialog);
	form -> addRow (tr ("Register"), registers);
	form -> addRow (tr ("Value"), value);
	form -> addRow (tr ("Allowed range"), range);

	const auto selectRegister = [this, processor, value, range] (int index)
		{
			if (index < 0 || stoppedCPU () != processor)
				return;

			const MCHEmul::Register& reg = processor -> internalRegister ((size_t) (index));
			const int width = (int) (reg.size () * 2);
			// Use a single row of bytes in the order accepted by CHANGEREG.
			const std::string current = MCHEmul::removeAll0
				(reg.values ().asString (MCHEmul::UByte::OutputFormat::_HEXA, '\0', 2, reg.size ()));

			value -> setText (QStringLiteral ("$") + QString::fromStdString (current).toUpper ());
			range -> setText (tr ("$%1 to $%2").arg (QString (width, '0'), QString (width, 'F')));
			value -> selectAll ();
		};
	connect (registers, QOverload <int>::of (&QComboBox::currentIndexChanged), &dialog, selectRegister);
	selectRegister (registers -> currentIndex ());

	QDialogButtonBox* buttons = new QDialogButtonBox
		(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
	connect (buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
	connect (buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
	form -> addRow (buttons);

	while (dialog.exec () == QDialog::Accepted)
	{
		// Recheck the attachment and pause state after the modal dialog.
		if (stoppedCPU () != processor)
			return;

		const MCHEmul::Register& reg =
			processor -> internalRegister ((size_t) (registers -> currentIndex ()));
		const int width = (int) (reg.size () * 2);
		const QString digits = hexadecimalDigits (value -> text ());
		if (digits.isEmpty () || digits.size () > width)
		{
			QMessageBox::warning (this, title,
				tr ("Enter a hexadecimal value in the range %1.").arg (range -> text ()));

			continue;
		}

		const std::string argument =
			(QStringLiteral ("$") + digits.rightJustified (width, '0')).toStdString ();
		MCHEmul::InfoStructure result;
		const bool executed = _resultWindow -> executeAction
			("CHANGEREG", { { "00", reg.name () }, { "01", argument } }, result);
		const std::string message = executed ? result.attribute ("ERROR") : std::string ();
		if (message == "No errors. Register changed")
			return;

		QMessageBox::warning (this, title, message.empty ()
			? tr ("Could not change the register.") : QString::fromStdString (message));
	}
}

// ---
void MCHEmul::QtMainWindow::setProgramCounter ()
{
	const MCHEmul::CPU* processor = stoppedCPU ();
	if (processor == nullptr)
		return;

	const QString title = tr ("Set Program Counter");
	const MCHEmul::Address maximum = processor -> architecture ().longestAddressPossible ();
	const int width = (int) (maximum.size () * 2);
	const QString current = QString::number (processor -> programCounter ().asAddress ().value (), 16)
		.toUpper ().rightJustified (width, '0');
	const QString last = QString::number (maximum.value (), 16).toUpper ().rightJustified (width, '0');
	const QString range = tr ("$%1 to $%2").arg (QString (width, '0'), last);

	QDialog dialog (this);
	dialog.setWindowTitle (title);
	QLineEdit* address = new QLineEdit (QStringLiteral ("$") + current, &dialog);
	QFormLayout* form = new QFormLayout (&dialog);
	form -> addRow (tr ("Address"), address);
	form -> addRow (tr ("Allowed range"), new QLabel (range, &dialog));

	QDialogButtonBox* buttons = new QDialogButtonBox
		(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
	connect (buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
	connect (buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
	form -> addRow (buttons);
	address -> selectAll ();

	while (dialog.exec () == QDialog::Accepted)
	{
		if (stoppedCPU () != processor)
			return;

		const QString digits = hexadecimalDigits (address -> text ());
		bool valid = false;
		const unsigned int target = digits.toUInt (&valid, 16);
		if (!valid || target > maximum.value ())
		{
			QMessageBox::warning (this, title,
				tr ("Enter a hexadecimal address in the range %1.").arg (range));

			continue;
		}

		const std::string argument =
			(QStringLiteral ("$") + digits.rightJustified (width, '0')).toStdString ();
		MCHEmul::InfoStructure result;
		const bool executed = _resultWindow -> executeAction ("SETPC", { { "00", argument } }, result);
		const std::string message = executed ? result.attribute ("ERROR") : std::string ();
		if (message == "No errors. Program Counter changed")
			return;

		QMessageBox::warning (this, title, message.empty ()
			? tr ("Could not change the program counter.") : QString::fromStdString (message));
	}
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
void MCHEmul::QtMainWindow::showBreakpoints ()
{
	if (computer () == nullptr || computer () -> cpu () == nullptr)
		return;

	if (_breakpointsWindow == nullptr)
		_breakpointsWindow = new BreakpointsWindow (*this);

	_breakpointsWindow -> refresh ();
	_breakpointsWindow -> show ();
	_breakpointsWindow -> raise ();
	_breakpointsWindow -> activateWindow ();
}

// ---
void MCHEmul::QtMainWindow::showHooks ()
{
	if (computer () == nullptr || computer () -> cpu () == nullptr)
		return;

	if (_hooksWindow == nullptr)
		_hooksWindow = new HooksWindow (*this);

	_hooksWindow -> refresh ();
	_hooksWindow -> show ();
	_hooksWindow -> raise ();
	_hooksWindow -> activateWindow ();
}

// ---
void MCHEmul::QtMainWindow::createMenus ()
{
	QMenu* file = menuBar () -> addMenu (tr ("&File"));
	_connectAction = file -> addAction (tr ("Connect..."));
	connect (_connectAction, &QAction::triggered, this, &QtMainWindow::connectPeripheral);
	_loadAction = file -> addAction (tr ("Load..."));
	connect (_loadAction, &QAction::triggered, this, &QtMainWindow::loadFile);
	_saveAsAction = file -> addAction (tr ("Save As..."));
	_saveAsAction -> setEnabled (false);
	connect (_saveAsAction, &QAction::triggered, this, &QtMainWindow::saveFileAs);
	connect (file, &QMenu::aboutToShow, this, &QtMainWindow::updateSaveAsAction);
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
	_speedMenu = control -> addMenu (tr ("Speed"));
	QActionGroup* speeds = new QActionGroup (_speedMenu);
	speeds -> setExclusive (true);

	for (int percent : { 10, 50, 100, 120, 150, 200 })
	{
		QAction* action = _speedMenu -> addAction (tr ("%1%").arg (percent));
		action -> setCheckable (true);
		action -> setData (percent);
		speeds -> addAction (action);
		connect (action, &QAction::triggered, this, [this, percent] ()
			{ setSpeedPercent (percent, false); });
	}

	_speedMenu -> addSeparator ();
	_otherSpeedAction = _speedMenu -> addAction (tr ("Other..."));
	_otherSpeedAction -> setCheckable (true);
	speeds -> addAction (_otherSpeedAction);
	connect (_otherSpeedAction, &QAction::triggered, this, &QtMainWindow::showSpeedSettings);
	connect (_speedMenu, &QMenu::aboutToShow, this, &QtMainWindow::updateSpeedMenu);
	updateSpeedMenu ();
	updateControlActions ();

	QMenu* devices = menuBar () -> addMenu (tr ("Devices"));
	addQueryAction (*devices, tr ("Connected Devices..."), this, &QtMainWindow::showConnectedDevices);
	devices -> addSeparator ();
	_datasetteAction = devices -> addAction (tr ("Datasette..."));
	connect (_datasetteAction, &QAction::triggered, this, &QtMainWindow::showDatasette);
	addQueryAction (*devices, tr ("Printers..."), this, &QtMainWindow::showPrinters);

	_inputMenu = devices -> addMenu (tr ("Input"));
	_assignJoystickAction = _inputMenu -> addAction (tr ("Assign Joystick..."));
	connect (_assignJoystickAction, &QAction::triggered, this, &QtMainWindow::assignJoystick);

	_audioMenu = devices -> addMenu (tr ("Audio"));
	_soundAction = _audioMenu -> addAction (tr ("Sound"));
	_soundAction -> setCheckable (true);
	connect (_soundAction, &QAction::triggered, this, &QtMainWindow::toggleSound);

	QMenu* view = menuBar () -> addMenu (tr ("View"));
	_crtEffectAction = view -> addAction (tr ("CRT Effect"));
	_crtEffectAction -> setCheckable (true);
	connect (_crtEffectAction, &QAction::triggered, this, &QtMainWindow::toggleCRTEffect);
	_gridAction = view -> addAction (tr ("Grid..."));
	_gridAction -> setCheckable (true);
	connect (_gridAction, &QAction::triggered, this, &QtMainWindow::configureGrid);
	connect (view, &QMenu::aboutToShow, this, &QtMainWindow::updateGridAction);
	view -> addSeparator ();
	_saveScreenshotAction = view -> addAction (tr ("Save Screenshot..."));
	connect (_saveScreenshotAction, &QAction::triggered, this, &QtMainWindow::saveScreenshot);

	QMenu* debug = menuBar () -> addMenu (tr ("Debug"));
	createDebugActions (*debug);
	debug -> addSeparator ();
	QMenu* cpu = debug -> addMenu (tr ("CPU"));
	addQueryAction (*cpu, tr ("Inspect..."), this, &QtMainWindow::showCPUInspector);
	QAction* editRegister = cpu -> addAction (tr ("Edit Register..."));
	QAction* setPC = cpu -> addAction (tr ("Set Program Counter..."));
	editRegister -> setEnabled (false);
	setPC -> setEnabled (false);
	connect (editRegister, &QAction::triggered, this, &QtMainWindow::editCPURegister);
	connect (setPC, &QAction::triggered, this, &QtMainWindow::setProgramCounter);
	connect (cpu, &QMenu::aboutToShow, this, [this, editRegister, setPC] ()
		{
			const MCHEmul::CPU* processor = stoppedCPU ();
			editRegister -> setEnabled (processor != nullptr && !processor -> internalRegisters ().empty ());
			setPC -> setEnabled (processor != nullptr);
		});

	QMenu* memory = debug -> addMenu (tr ("Memory"));
	addQueryAction (*memory, tr ("Inspect..."), this, &QtMainWindow::showMemoryInspector);
	addQueryAction (*memory, tr ("Structure..."), this, &QtMainWindow::showMemoryStructure);
	addQueryAction (*memory, tr ("Decompile..."), this, &QtMainWindow::decompileMemory);
	addQueryAction (*memory, tr ("Memory Analysis..."), this, &QtMainWindow::analyzeMemory);

	addQueryAction (*debug, tr ("Breakpoints..."), this, &QtMainWindow::showBreakpoints);
	debug -> addSeparator ();
	addQueryAction (*debug, tr ("Chips..."), this, &QtMainWindow::showChipInspector);
	addQueryAction (*debug, tr ("Interrupts..."), this, &QtMainWindow::showInterrupts);
	debug -> addSeparator ();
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
void MCHEmul::QtMainWindow::createDebugActions (QMenu& menu)
{
	_debugOnAction = menu.addAction (tr ("Debug On..."));
	_debugOffAction = menu.addAction (tr ("Debug Off"));
	_debugIntOnAction = menu.addAction (tr ("Debug Int On..."));
	_debugIntOffAction = menu.addAction (tr ("Debug Int Off"));

	connect (_debugOnAction, &QAction::triggered, this, [this] () { configureDebug (false); });
	connect (_debugOffAction, &QAction::triggered, this, [this] () { runDebugCommand ("DEBUGOFF"); });
	connect (_debugIntOnAction, &QAction::triggered, this, [this] () { configureDebug (true); });
	connect (_debugIntOffAction, &QAction::triggered, this, [this] () { runDebugCommand ("IDEBUGOFF"); });
	connect (&menu, &QMenu::aboutToShow, this, &QtMainWindow::updateDebugActions);
	updateDebugActions ();
}

// ---
void MCHEmul::QtMainWindow::updateDebugActions ()
{
	const MCHEmul::Computer* machine = computer ();
	const bool interrupt = machine != nullptr && MCHEmul::CPUInterrupt::debug (machine);
	const bool general = machine != nullptr && !interrupt && machine -> deepDebug ();
	const bool idle = machine != nullptr && !general && !MCHEmul::CPUInterrupt::debug ();

	_debugOnAction -> setEnabled (idle);
	_debugOffAction -> setEnabled (general);
	_debugIntOnAction -> setEnabled (idle);
	_debugIntOffAction -> setEnabled (interrupt && !MCHEmul::CPUInterrupt::debugStopPending ());
}

// ---
void MCHEmul::QtMainWindow::configureDebug (bool interrupts)
{
	const MCHEmul::Computer* machine = computer ();
	QAction* start = interrupts ? _debugIntOnAction : _debugOnAction;
	updateDebugActions ();
	if (!start -> isEnabled ())
		return;

	const QString title = interrupts ? tr ("Debug Int On") : tr ("Debug On");
	const unsigned int lastAddress =
		machine -> cpu () -> architecture ().longestAddressPossible ().value ();

	QDialog dialog (this);
	dialog.setWindowTitle (title);
	QVBoxLayout* layout = new QVBoxLayout (&dialog);
	QFormLayout* form = new QFormLayout;
	layout -> addLayout (form);

	QLineEdit* path = new QLineEdit (&dialog);
	QPushButton* browse = new QPushButton (tr ("Browse..."), &dialog);
	QHBoxLayout* fileRow = new QHBoxLayout;
	fileRow -> addWidget (path);
	fileRow -> addWidget (browse);
	form -> addRow (tr ("Output file"), fileRow);

	QCheckBox* append = new QCheckBox (tr ("Keep existing contents (append)"), &dialog);
	append -> setChecked (!interrupts);
	append -> setEnabled (false);
	form -> addRow (append);
	connect (path, &QLineEdit::textChanged, &dialog, [append] (const QString& name)
		{ append -> setEnabled (QFileInfo (name.trimmed ()).isFile ()); });
	connect (browse, &QPushButton::clicked, &dialog, [&dialog, path] ()
		{
			const QString name = QFileDialog::getSaveFileName (&dialog, tr ("Debug Output"),
				path -> text (), tr ("Log files (*.log);;All files (*)"), nullptr,
				QFileDialog::DontConfirmOverwrite);
			if (!name.isEmpty ())
				path -> setText (name);
		});

	QCheckBox* cpu = nullptr;
	QCheckBox* limit = nullptr;
	QLineEdit* from = nullptr;
	QLineEdit* to = nullptr;
	QListWidget* chips = nullptr;
	QListWidget* devices = nullptr;
	QListWidget* memory = nullptr;

	if (!interrupts)
	{
		cpu = new QCheckBox (tr ("Trace CPU"), &dialog);
		cpu -> setChecked (true);
		form -> addRow (cpu);

		limit = new QCheckBox (tr ("Limit CPU trace to address range"), &dialog);
		form -> addRow (limit);
		from = new QLineEdit (QStringLiteral ("$0"), &dialog);
		to = new QLineEdit (QStringLiteral ("$") + QString::number (lastAddress, 16).toUpper (), &dialog);
		form -> addRow (tr ("From"), from);
		form -> addRow (tr ("To"), to);

		const auto updateRange = [cpu, limit, from, to] ()
			{
				limit -> setEnabled (cpu -> isChecked ());
				from -> setEnabled (cpu -> isChecked () && limit -> isChecked ());
				to -> setEnabled (from -> isEnabled ());
			};
		connect (cpu, &QCheckBox::toggled, &dialog, updateRange);
		connect (limit, &QCheckBox::toggled, &dialog, updateRange);
		updateRange ();

		QTabWidget* sources = new QTabWidget (&dialog);
		const auto addSources = [sources] (const QString& label, const auto& elements, const auto& name)
			{
				QListWidget* list = new QListWidget (sources);
				QListWidgetItem* all = new QListWidgetItem (tr ("All"), list);
				all -> setCheckState (Qt::Unchecked);
				all -> setFlags (all -> flags ().setFlag (Qt::ItemIsEnabled, !elements.empty ()));
				for (const auto& entry : elements)
				{
					QListWidgetItem* item = new QListWidgetItem
						(tr ("%1 (ID %2)").arg (QString::fromStdString (name (*entry.second))).arg (entry.first),
						 list);
					item -> setData (Qt::UserRole, entry.first);
					item -> setCheckState (Qt::Unchecked);
				}

				connect (list, &QListWidget::itemChanged, list, [list, all] (QListWidgetItem* item)
					{
						if (item != all)
							return;

						const bool individual = all -> checkState () != Qt::Checked;
						for (int i = 1; i < list -> count (); i++)
						{
							QListWidgetItem* row = list -> item (i);
							row -> setFlags (row -> flags ().setFlag (Qt::ItemIsEnabled, individual));
						}
					});
				sources -> addTab (list, label);

				return (list);
			};
		const auto elementName = [] (const MCHEmul::MotherboardElement& element)
			{
				const std::string& name = element.attribute ("Name");
				return (name.empty () ? element.className () : name);
			};
		chips = addSources (tr ("Chips"), machine -> chips (), elementName);
		devices = addSources (tr ("I/O Devices"), machine -> devices (), elementName);
		memory = addSources (tr ("Memory Subsets"), machine -> memory () -> subsets (),
			[] (const MCHEmul::PhysicalStorageSubset& subset) { return (subset.name ()); });
		layout -> addWidget (sources);
	}

	QDialogButtonBox* buttons = new QDialogButtonBox
		(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
	connect (buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
	connect (buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
	layout -> addWidget (buttons);

	while (dialog.exec () == QDialog::Accepted && computer () == machine)
	{
		const QFileInfo file (path -> text ().trimmed ());
		if (file.fileName ().isEmpty () || !QFileInfo (file.absolutePath ()).isDir () ||
			(file.exists () && !file.isFile ()))
		{
			QMessageBox::warning (this, title, tr ("Choose a file in an existing folder."));

			continue;
		}

		const bool keep = file.isFile () && append -> isChecked ();
		MCHEmul::Attributes parameters;
		int position = 0;
		const auto add = [&parameters, &position] (const std::string& value)
			{
				parameters.emplace ((position < 10 ? "0" : "") + std::to_string (position), value);
				position++;
			};

		add (QFile::encodeName (file.absoluteFilePath ()).toStdString ());
		if (!interrupts)
			add (cpu -> isChecked () ? "YES" : "NO");
		add (keep ? "YES" : "NO");

		if (!interrupts)
		{
			if (cpu -> isChecked () && limit -> isChecked ())
			{
				const auto readAddress = [] (QString text, bool& ok)
					{
						text = text.trimmed ();
						if (text.startsWith ('$'))
							text.remove (0, 1);
						else if (text.startsWith ("0x", Qt::CaseInsensitive))
							text.remove (0, 2);

						return (text.toULongLong (&ok, 16));
					};
				bool fromOk = false, toOk = false;
				const qulonglong first = readAddress (from -> text (), fromOk);
				const qulonglong last = readAddress (to -> text (), toOk);
				if (!fromOk || !toOk || first > last || last > lastAddress)
				{
					QMessageBox::warning (this, title, tr ("Enter a valid hexadecimal address range."));

					continue;
				}

				add ("D:$" + QString::number (first, 16).toUpper ().toStdString () +
					"-$" + QString::number (last, 16).toUpper ().toStdString ());
			}

			const auto addSelected = [&add] (const QListWidget& list,
				const std::string& all, const std::string& prefix)
				{
					if (list.item (0) -> checkState () == Qt::Checked)
					{
						add (all);

						return;
					}

					for (int i = 1; i < list.count (); i++)
						if (list.item (i) -> checkState () == Qt::Checked)
							add (prefix + std::to_string (list.item (i) -> data (Qt::UserRole).toInt ()));
				};
			addSelected (*chips, "ALLCHIP", "C:");
			addSelected (*devices, "ALLIO", "I:");
			addSelected (*memory, "ALLMEM", "M:");
			if (!cpu -> isChecked () && position == 3)
			{
				QMessageBox::warning (this, title, tr ("Select at least one trace source."));

				continue;
			}
		}

		if (file.isFile () && !keep && QMessageBox::question (this, title,
			tr ("Overwrite %1?").arg (file.absoluteFilePath ()),
			QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
			continue;

		updateDebugActions ();
		if (computer () != machine || !start -> isEnabled ())
			return;
		if (runDebugCommand (interrupts ? "IDEBUGON" : "DEBUGON", parameters))
			return;
	}
}

// ---
bool MCHEmul::QtMainWindow::runDebugCommand
	(const std::string& name, const MCHEmul::Attributes& parameters)
{
	MCHEmul::InfoStructure result;
	const bool executed = _resultWindow -> executeAction (name, parameters, result);
	const bool success = executed && result.attribute ("ERROR") == "No errors";

	updateDebugActions ();
	if (!success)
		QMessageBox::warning (this, tr ("Debug"), executed
			? QString::fromStdString (result.attribute ("ERROR"))
			: tr ("Could not execute %1.").arg (QString::fromStdString (name)));

	return (success);
}

// ---
const MCHEmul::CPU* MCHEmul::QtMainWindow::stoppedCPU () const
{
	const MCHEmul::Computer* machine = computer ();

	return (machine != nullptr && !machine -> isRunning () ? machine -> cpu () : nullptr);
}

// ---
QString MCHEmul::QtMainWindow::hexadecimalDigits (const QString& text) const
{
	QString digits = text.trimmed ();
	if (digits.startsWith ('$'))
		digits.remove (0, 1);

	static const QRegularExpression hex (QStringLiteral ("\\A[0-9A-Fa-f]+\\z"));
	if (!hex.match (digits).hasMatch ())
		return (QString ());

	int first = 0;
	while (first + 1 < digits.size () && digits.at (first) == '0')
		first++;

	return (digits.mid (first).toUpper ());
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

// ---
QString MCHEmul::QtMainWindow::savePattern (const MCHEmul::IOPeripheral& peripheral) const
{
	const auto* mounted = _emulator == nullptr ? nullptr : _emulator -> mountedFile (peripheral.id ());
	if (mounted == nullptr)
		return (QString ());

	const PeripheralFileOptions options = peripheralFileOptions (peripheral);
	for (const PeripheralFileFormat& format : options._saveFormats)
		if (format._type == mounted -> _type)
			return (format._pattern);

	return (QString ());
}

// ---
void MCHEmul::QtMainWindow::updateSaveAsAction ()
{
	const MCHEmul::Computer* machine = computer ();
	if (machine != nullptr)
		for (const auto& peripheral : machine -> peripherals ())
			if (!savePattern (*peripheral.second).isEmpty ())
			{
				_saveAsAction -> setEnabled (true);
				return;
			}

	_saveAsAction -> setEnabled (false);
}

// ---
void MCHEmul::QtMainWindow::updateGridAction ()
{
	const MCHEmul::Computer* machine = computer ();
	const MCHEmul::Screen* screen = (machine == nullptr) ? nullptr : machine -> screen ();

	_gridAction -> setEnabled (screen != nullptr);
	_gridAction -> setChecked (screen != nullptr && screen -> drawGrid ());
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
