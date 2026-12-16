#pragma once

class Supermarket;

// Bonus 1 -- Interactive Console Mode.
// Prints a snapshot of the whole system after every time step and waits for Enter.
// It only READS the engine (through getters / toArray); it never changes any list.
class ConsoleView
{
public:
	static void run(Supermarket& sm);            // step -> snapshot -> wait, until the simulation ends
	static void printSnapshot(Supermarket& sm);  // one snapshot of the current state
};
