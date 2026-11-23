#pragma once
#include <string>
using namespace std;

class Supermarket;

// Input / output files only. No simulation logic here.
namespace FileIO
{
	// Reads counters, utilities, AutoE, initial products and events into the supermarket.
	bool loadInput(const string& fileName, Supermarket& sm);

	// Writes: customer lines, operations log, sort reports, statistics.
	bool writeOutput(const string& fileName, Supermarket& sm);
}
