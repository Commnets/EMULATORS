#include <QTCONSOLE/QtMainWindow.hpp>
#include <CORE/Computer.hpp>
#include <CORE/ComputerHook.hpp>
#include <CORE/CPU.hpp>
#include <CORE/CPUInterrupt.hpp>
#include <CORE/Memory.hpp>
#include <QAction>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QStringList>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QFormLayout>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLayout>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QTreeWidget>
#include <climits>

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
