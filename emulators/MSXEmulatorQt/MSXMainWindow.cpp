#include "MSXMainWindow.hpp"
#include <CORE/Typewriter.hpp>
#include <MSX/AY38910.hpp>
#include <MSX/CommandBuilder.hpp>
#include <MSX/Datasette.hpp>
#include <MSX/FileIO.hpp>
#include <MSX/MSX.hpp>
#include <MSX/OSIO.hpp>
#include <MSX/PSG.hpp>
#include <QtGui/QColor>
#include <QtGui/QIcon>
#include <QtGui/QPixmap>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QFormLayout>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QSpinBox>
#include <algorithm>
#include <utility>

// ---
MSX::MSXMainWindow::MSXMainWindow ()
	: MCHEmul::QtMainWindow (tr ("MSX"),
		new MSX::CommandBuilder,
		QStringLiteral ("MSXEmulator_UserGuide.docx")),
	  _machineMenu (addMachineMenu (tr ("MSX"))),
	  _vdpEventsAction (nullptr)
{
	addQueryAction (*_machineMenu, tr ("VDP Status..."), this, &MSXMainWindow::showVDPStatus);
	addQueryAction (*_machineMenu, tr ("PSG Status..."), this, &MSXMainWindow::showPSGStatus);

	_machineMenu -> addSeparator ();
	addQueryAction (*_machineMenu, tr ("Pattern Name Table..."), this, &MSXMainWindow::showPatternNameTable);
	addQueryAction (*_machineMenu, tr ("Pattern Generation Table..."), this, &MSXMainWindow::showPatternGenerationTable);
	addQueryAction (*_machineMenu, tr ("Color Name Table..."), this, &MSXMainWindow::showColorNameTable);
	addQueryAction (*_machineMenu, tr ("Draw Sprites..."), this, &MSXMainWindow::showSprites);

	_machineMenu -> addSeparator ();
	addQueryAction (*_machineMenu, tr ("VDP Memory..."), this, &MSXMainWindow::showVDPMemory);
	connect (_machineMenu -> addAction (tr ("Set VDP Memory...")),
		&QAction::triggered, this, &MSXMainWindow::setVDPMemory);

	_machineMenu -> addSeparator ();
	_vdpEventsAction = _machineMenu -> addAction (tr ("Show VDP Events"));
	_vdpEventsAction -> setCheckable (true);
	_vdpEventsAction -> setEnabled (false);
	connect (_vdpEventsAction, &QAction::triggered, this, &MSXMainWindow::toggleVDPEvents);
	connect (_machineMenu, &QMenu::aboutToShow, this, &MSXMainWindow::updateVDPEventsAction);
}

// ---
void MSX::MSXMainWindow::setMachineName (const std::string& name)
{
	const QString mN = QString::fromStdString (name);

	setWindowTitle (tr ("MSX - %1").arg (mN));
	_machineMenu -> setTitle (mN);
}

// ---
bool MSX::MSXMainWindow::acceptsEmulatedKey (SDL_Scancode key) const
{
	const auto* input =
		static_cast <const MSX::InputOSSystem*> (computer () -> inputOSSystem ());

	return (!input -> keystrokesFor (key).empty ());
}

// ---
void MSX::MSXMainWindow::joystickAssignmentChanged
	(MCHEmul::Emulator& emulator, int oldId, int)
{
	auto* machine = static_cast <MSX::MSXComputer*> (emulator.computer ());
	if (machine == nullptr || machine -> psg () == nullptr)
		return;

	auto* ay = dynamic_cast <MSX::AY38910*> (machine -> psg () -> soundChip ());
	if (ay != nullptr)
		ay -> releaseJoystick (oldId);
}

// ---
MCHEmul::QtMainWindow::PeripheralFileOptions MSX::MSXMainWindow::peripheralFileOptions
	(const MCHEmul::IOPeripheral& peripheral) const
{
	if (const auto* datasette = dynamic_cast <const MSX::DatasetteInjection*> (&peripheral))
	{
		const PeripheralFileFormat cas { QStringLiteral ("*.cas"), typeid (MSX::CASFileData) };
		PeripheralFileOptions result { tr ("Datasette (Injection)"), { cas }, { } };
		const auto& blocks = datasette -> data ()._data;
		if (std::any_of (blocks.begin (), blocks.end (),
			[] (const MCHEmul::DataMemoryBlock& block) { return (block.size () != 0); }))
			result._saveFormats.emplace_back (cas);

		return (result);
	}

	if (dynamic_cast <const MCHEmul::Typewriter*> (&peripheral) != nullptr)
		return (PeripheralFileOptions { tr ("Typewriter"),
			{ { QStringLiteral ("*.key"), typeid (MCHEmul::KeystrokeData) } }, { } });

	return (MCHEmul::QtMainWindow::peripheralFileOptions (peripheral));
}

// ---
void MSX::MSXMainWindow::peripheralFileLoaded (MCHEmul::Emulator& emulator, int id)
{
	auto* typewriter = dynamic_cast <MCHEmul::Typewriter*> (emulator.computer () -> peripheral (id));
	if (typewriter != nullptr)
		typewriter -> executeCommand (MCHEmul::InputOSSystemPeripheral::_PLAY, { });
}

// ---
void MSX::MSXMainWindow::fillGridColors (QComboBox& colors) const
{
	// Keep the TMS99xx palette indices used by GRIDON.
	// Color 0 is transparent and is omitted from the selector.
	const std::pair <QString, unsigned int> palette [] =
		{ { tr ("Black"),        0x000000 },
		  { tr ("Medium Green"), 0x3eb849 },
		  { tr ("Light Green"),  0x74d07d },
		  { tr ("Dark Blue"),    0x5955e0 },
		  { tr ("Light Blue"),   0x8076f1 },
		  { tr ("Dark Red"),     0xb95e51 },
		  { tr ("Cyan"),         0x65dbef },
		  { tr ("Medium Red"),   0xdb6569 },
		  { tr ("Light Red"),    0xff897d },
		  { tr ("Dark Yellow"),  0xccc35e },
		  { tr ("Light Yellow"), 0xded087 },
		  { tr ("Dark Green"),   0x3aa242 },
		  { tr ("Magenta"),      0xb766b5 },
		  { tr ("Gray"),         0xcccccc },
		  { tr ("White"),        0xffffff } };

	QPixmap swatch (16, 16);
	unsigned int index = 1;
	for (const auto& color : palette)
	{
		swatch.fill (QColor::fromRgb (color.second));
		colors.addItem (QIcon (swatch), color.first, index);
		index++;
	}
}

// ---
void MSX::MSXMainWindow::vdpMemory (bool write)
{
	const auto* machine = static_cast <const MSX::MSXComputer*> (computer ());
	const MSX::VDP* vdp = (machine == nullptr) ? nullptr : machine -> vdp ();
	if (vdp == nullptr || vdp -> videoMemorySize () == 0)
		return;

	// The VDP has its own address space, independent of the CPU memory map.
	const int last = (int) (vdp -> videoMemorySize () - 1);

	QDialog dialog (this);
	dialog.setWindowTitle (write ? tr ("Set VDP Memory") : tr ("VDP Memory"));
	QFormLayout layout (&dialog);

	QSpinBox initialAddress;
	initialAddress.setRange (0, last);
	initialAddress.setDisplayIntegerBase (16);
	initialAddress.setPrefix (QStringLiteral ("$"));
	layout.addRow (tr ("Initial address"), &initialAddress);

	QCheckBox range (tr ("Address range"));
	range.setChecked (!write);
	layout.addRow (&range);

	QSpinBox finalAddress;
	finalAddress.setRange (0, last);
	finalAddress.setDisplayIntegerBase (16);
	finalAddress.setPrefix (QStringLiteral ("$"));
	finalAddress.setValue (write ? 0 : qMin (255, last));
	finalAddress.setEnabled (range.isChecked ());
	layout.addRow (tr ("Final address"), &finalAddress);

	connect (&range, &QCheckBox::toggled, &finalAddress, &QSpinBox::setEnabled);
	connect (&initialAddress, QOverload <int>::of (&QSpinBox::valueChanged),
		&finalAddress, &QSpinBox::setMinimum);

	QSpinBox value;
	if (write)
	{
		value.setRange (0, 255);
		value.setDisplayIntegerBase (16);
		value.setPrefix (QStringLiteral ("$"));
		layout.addRow (tr ("Value"), &value);
	}

	QDialogButtonBox buttons (QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
	connect (&buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
	connect (&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
	layout.addRow (&buttons);

	if (dialog.exec () != QDialog::Accepted)
		return;

	std::string parameters = " " + std::to_string (initialAddress.value ());
	if (range.isChecked ())
		parameters += " " + std::to_string (finalAddress.value ());

	// Only read operations can be repeated by the inspector's Refresh button.
	if (write)
	{
		if (!executeMachineCommand ("SETVDPMEMORY" + parameters + " " + std::to_string (value.value ())))
			QMessageBox::warning (this, dialog.windowTitle (),
				tr ("Could not execute the VDP memory command."));
	}
	else
		showCommandResult (tr ("VDP Memory"), "VDPMEMORY" + parameters);
}

// ---
void MSX::MSXMainWindow::toggleVDPEvents (bool enabled)
{
	executeMachineCommand (enabled ? "VDPEVENTS ON" : "VDPEVENTS OFF");
	updateVDPEventsAction ();
}

// ---
void MSX::MSXMainWindow::updateVDPEventsAction ()
{
	const auto* machine = static_cast <const MSX::MSXComputer*> (computer ());
	const MSX::VDP* vdp = (machine == nullptr) ? nullptr : machine -> vdp ();

	_vdpEventsAction -> setEnabled (vdp != nullptr);
	_vdpEventsAction -> setChecked (vdp != nullptr && vdp -> showEvents ());
}
