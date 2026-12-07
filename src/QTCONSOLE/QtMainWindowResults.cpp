#include <QTCONSOLE/QtMainWindow.hpp>
#include <ASSEMBLER/ByteCode.hpp>
#include <CORE/Command.hpp>
#include <CORE/Computer.hpp>
#include <CORE/CPU.hpp>
#include <CORE/FmterBuilder.hpp>
#include <CORE/Memory.hpp>
#include <QtCore/QRegularExpression>
#include <QtCore/QStringList>
#include <QtGui/QFontDatabase>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLayout>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QPushButton>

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
