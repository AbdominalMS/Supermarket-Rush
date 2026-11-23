#pragma once
#include <string>

class Supermarket;

// Input / output files only. No simulation logic here.
namespace FileIO
{
	// Reads counters, utilities, AutoE, initial products and events into the supermarket.
	bool loadInput(const std::string& fileName, Supermarket& sm);

	// Writes: customer lines, operations log, sort reports, statistics.
	bool writeOutput(const std::string& fileName, Supermarket& sm);
}
