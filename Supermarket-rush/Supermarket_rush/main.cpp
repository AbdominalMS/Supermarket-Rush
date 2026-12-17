#include <iostream>
#include <string>
#include "Supermarket/Supermarket.h"
#include "Views/ConsoleView.h"
#include "Views/GuiView.h"
using namespace std;

int main()
{
	string inputFile, outputFile;
	cout << "Input file name: ";
	cin >> inputFile;
	cout << "Output file name: ";
	cin >> outputFile;

	int mode = 1;
	cout << "Run mode: 1) Silent   2) Interactive (console)   3) GUI (window)\nChoose 1, 2 or 3: ";
	if (!(cin >> mode))
		mode = 1;                 // anything that is not a number -> Silent
	cin.clear();
	cin.ignore(10000, '\n');      // drop the rest of the line so "press Enter" works in Interactive mode

	// Bonus 3: Switch mode uses the distance table at the end of the input file
	string answer;
	cout << "Smart Lane Switching mode? (y/n): ";
	getline(cin, answer);
	bool switchMode = !answer.empty() && (answer[0] == 'y' || answer[0] == 'Y');

	Supermarket supermarket;
	if (!supermarket.loadInput(inputFile))
	{
		cout << "Could not open " << inputFile << "\n";
		return 1;
	}

	supermarket.setSwitchMode(switchMode);
	if (switchMode && !supermarket.isSwitchMode())
		cout << "No distance table at the end of " << inputFile << ", so switching stays off.\n";

	// Every mode uses the same engine. The views only call step() and read the lists.
	if (mode == 2)
		ConsoleView::run(supermarket);
	else if (mode == 3)
		GuiView::run(supermarket);

	supermarket.simulate();   // Silent mode runs everything here; after the GUI it finishes any steps left

	if (!supermarket.writeOutput(outputFile))
	{
		cout << "Could not write " << outputFile << "\n";
		return 1;
	}

	cout << "Simulation finished. Output written to " << outputFile << "\n";
	return 0;
}
