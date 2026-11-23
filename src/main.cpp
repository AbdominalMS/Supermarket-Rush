#include <iostream>
#include <string>
#include "Supermarket/Supermarket.h"
using namespace std;

int main()
{
	string inputFile, outputFile;
	cout << "Input file name: ";
	cin >> inputFile;
	cout << "Output file name: ";
	cin >> outputFile;

	Supermarket supermarket;
	if (!supermarket.loadInput(inputFile))
	{
		cout << "Could not open " << inputFile << "\n";
		return 1;
	}

	supermarket.simulate();

	if (!supermarket.writeOutput(outputFile))
	{
		cout << "Could not write " << outputFile << "\n";
		return 1;
	}

	cout << "Simulation finished. Output written to " << outputFile << "\n";
	return 0;
}
