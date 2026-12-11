#include <QTCONSOLE/QtMainWindow.hpp>
#include <CORE/Computer.hpp>
#include <CORE/CPU.hpp>
#include <CORE/FileIO.hpp>
#include <QAction>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QSignalBlocker>
#include <QtCore/QStringList>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QFormLayout>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLayout>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QTreeWidget>
#include <algorithm>
#include <map>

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
	if (_rows.count (peripheral._id) != 0 ||
		!_window.peripheralConnectionOptions (_emulator, peripheral._id)._available)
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

	const int id = peripheral -> id ();
	if (_emulator.connectDataToPeripheral (path, id) == nullptr)
	{
		_status -> setText (tr ("The peripheral could not load this file."));

		return;
	}

	_window.peripheralFileLoaded (_emulator, id);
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
