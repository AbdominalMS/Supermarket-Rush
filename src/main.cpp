#include <iostream>
#include <string>
#include "Supermarket/Supermarket.h"

int main()
{
	std::string inputFile, outputFile;
	std::cout << "Input file name: ";
	std::cin >> inputFile;
	std::cout << "Output file name: ";
	std::cin >> outputFile;

	Supermarket supermarket;
	if (!supermarket.loadInput(inputFile))
	{
		std::cout << "Could not open " << inputFile << "\n";
		return 1;
	}

	supermarket.simulate();

	if (!supermarket.writeOutput(outputFile))
	{
		std::cout << "Could not write " << outputFile << "\n";
		return 1;
	}

	std::cout << "Simulation finished. Output written to " << outputFile << "\n";
	return 0;
}
