#include "C64MainWindow.hpp"
#include <C64/OSIO.hpp>
#include <CORE/Computer.hpp>

// ---
C64::C64MainWindow::C64MainWindow ()
	: MCHEmul::QtMainWindow (tr ("Commodore 64"))
{
	addPendingAction (inputMenu (), tr ("Paddles..."), this, &C64MainWindow::configurePaddles);
	addPendingAction (inputMenu (), tr ("Light Pen..."), this, &C64MainWindow::configureLightPen);
	addPendingAction (audioMenu (), tr ("SID Backend..."), this, &C64MainWindow::selectSIDBackend);

	QMenu* c64 = debugMenu ().addMenu (tr ("C64"));
	addPendingAction (*c64, tr ("VIC-II..."), this, &C64MainWindow::showVICIIStatus);
	addPendingAction (*c64, tr ("VIC-II Events..."), this, &C64MainWindow::showVICIIEvents);
	addPendingAction (*c64, tr ("CIA 1..."), this, &C64MainWindow::showCIA1Status);
	addPendingAction (*c64, tr ("CIA 2..."), this, &C64MainWindow::showCIA2Status);
	addPendingAction (*c64, tr ("PLA..."), this, &C64MainWindow::showPLAStatus);
	addPendingAction (*c64, tr ("SID..."), this, &C64MainWindow::showSIDStatus);
	c64 -> addSeparator ();
	addPendingAction (*c64, tr ("Screen Memory..."), this, &C64MainWindow::showScreenMemory);
	addPendingAction (*c64, tr ("Color Memory..."), this, &C64MainWindow::showColorMemory);
	addPendingAction (*c64, tr ("Bitmap Memory..."), this, &C64MainWindow::showBitmapMemory);
	addPendingAction (*c64, tr ("Sprite Memory..."), this, &C64MainWindow::showSpritesMemory);
	addPendingAction (*c64, tr ("Draw Sprites..."), this, &C64MainWindow::showSprites);
	addPendingAction (*c64, tr ("Draw Characters..."), this, &C64MainWindow::showCharacters);
	c64 -> addSeparator ();
	addPendingAction (*c64, tr ("Raster Interrupt Positions..."), this, &C64MainWindow::configureRasterInterruptPositions);
}

// ---
bool C64::C64MainWindow::acceptsEmulatedKey (SDL_Scancode key) const
{
	const auto* input = static_cast <const C64::InputOSSystem*> (computer () -> inputOSSystem ());

	return (key == C64::InputOSSystem::_RESTOREKEY || !input -> keystrokesFor (key).empty ());
}
