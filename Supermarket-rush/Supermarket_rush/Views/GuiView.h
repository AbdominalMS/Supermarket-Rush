#pragma once

class Supermarket;

// Bonus 2 -- Graphical User Interface (Win32 + GDI, both part of Windows; nothing to install).
// Opens a window that draws the simulation state after every time step, with
// Step / Play-Pause / Slower / Faster buttons. Like ConsoleView it only READS the
// engine's lists and calls Supermarket::step(); there is no second simulation.
// run() returns when the user closes the window.
class GuiView
{
public:
	static void run(Supermarket& sm);
};
