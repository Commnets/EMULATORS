#include <QTCONSOLE/QtMainWindow.hpp>
#include <CORE/CPU.hpp>
#include <QAction>
#include <QActionGroup>
#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QFileInfo>
#include <QtCore/QUrl>
#include <QtCore/QtGlobal>
#include <QtGui/QDesktopServices>
#include <QtGui/QPixmap>
#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLayout>
#include <QtWidgets/QMenuBar>
#include <QtWidgets/QMessageBox>

// Refer to the rcc initializer so the linker pulls the resources from the static library.
extern int QT_MANGLE_NAMESPACE (qInitResources_qtconsole) ();

// ---
QMenu* MCHEmul::QtMainWindow::addMachineMenu (const QString& title)
{
	QMenu* menu = new QMenu (title, menuBar ());
	menuBar () -> insertMenu (_helpMenu -> menuAction (), menu);

	return (menu);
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
	addQueryAction (*devices, tr ("Typewriter..."), this, &QtMainWindow::showTypewriter);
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
