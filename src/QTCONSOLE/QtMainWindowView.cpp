#include <QTCONSOLE/QtMainWindow.hpp>
#include <CORE/Computer.hpp>
#include <CORE/Screen.hpp>
#include <QAction>
#include <QtCore/QFileInfo>
#include <QtCore/QSaveFile>
#include <QtCore/QSize>
#include <QtGui/QImage>
#include <QtGui/QScreen>
#include <QtGui/QWindow>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QFormLayout>
#include <QtWidgets/QLayout>
#include <QtWidgets/QMessageBox>
#include <numeric>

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
void MCHEmul::QtMainWindow::updateGridAction ()
{
	const MCHEmul::Computer* machine = computer ();
	const MCHEmul::Screen* screen = (machine == nullptr) ? nullptr : machine -> screen ();

	_gridAction -> setEnabled (screen != nullptr);
	_gridAction -> setChecked (screen != nullptr && screen -> drawGrid ());
}
