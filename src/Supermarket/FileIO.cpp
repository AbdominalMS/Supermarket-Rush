#include "FileIO.h"
#include <fstream>
#include "Supermarket.h"
#include "../Models/Product.h"
#include "../Models/Customer.h"
#include "../Models/Counter.h"
#include "../Events/CustomerEvents.h"
#include "../Events/ProductEvents.h"
#include "../Events/UndoEvent.h"

bool FileIO::loadInput(const std::string& fileName, Supermarket& sm)
{
	std::ifstream in(fileName);
	if (!in)
		return false;

	// TODO:
	// 1. N PAY BAG PE PS
	// 2. N counter lines: TYP OT BA BD          -> sm.setCounters(...)
	// 3. AutoE                                  -> sm.setUtilities(...)
	// 4. P, then P product lines                -> sm.addInitialProduct(new Product(...))
	// 5. M, then M event lines (C L U A D M R F G O Z) -> sm.addEvent(new ...Event(...))
	return true;
}

bool FileIO::writeOutput(const std::string& fileName, Supermarket& sm)
{
	std::ofstream out(fileName);
	if (!out)
		return false;

	// TODO:
	// 1. "FT ID CT WT ST ITEMS TOTAL STATUS" + one line per done customer
	// 2. "--- Operations Log ---"
	// 3. sort reports
	// 4. "--- Statistics ---"
	return true;
}
