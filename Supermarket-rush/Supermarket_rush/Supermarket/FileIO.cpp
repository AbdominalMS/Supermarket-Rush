#include "FileIO.h"
#include <fstream>
#include "Supermarket.h"
#include "../Models/Product.h"
#include "../Models/Customer.h"
#include "../Models/Counter.h"
#include "../Events/CustomerEvents.h"
#include "../Events/ProductEvents.h"
#include "../Events/UndoEvent.h"

bool FileIO::loadInput(const string& fileName, Supermarket& sm)
{
	ifstream in(fileName);
	if (!in)
		return false;

	int n = 0, pay = 0, bag = 0, pe = 0, ps = 0;
	if (!(in >> n >> pay >> bag >> pe >> ps))
		return false;

	Counter** counters = (n > 0) ? new Counter * [n] : nullptr;
	for (int i = 0; i < n; i++)
	{
		char typ;
		int ot = 0, ba = 0, bd = 0;
		in >> typ >> ot >> ba >> bd;

		CounterType cType = (typ == 'E') ? CounterType::EXPRESS : CounterType::STANDARD;
		counters[i] = new Counter(i + 1, cType, ot, ba, bd);
	}
	sm.setCounters(counters, n);

	int autoE = 0;
	in >> autoE;
	sm.setUtilities(pay, bag, pe, ps, autoE);

	int pCount = 0;
	in >> pCount;
	for (int i = 0; i < pCount; i++)
	{
		int pid = 0, price = 0, stock = 0;
		string name, category;
		in >> pid >> name >> category >> price >> stock;

		Product* p = new Product(pid, name, category, price, stock);
		if (!sm.addInitialProduct(p))
			delete p;
	}

	int m = 0;
	in >> m;
	for (int i = 0; i < m; i++)
	{
		char code;
		if (!(in >> code))
			break;

		Event* ev = nullptr;
		switch (code)
		{
		case 'C': 
		{
			char typ;
			int ts = 0, id = 0, k = 0;
			in >> typ >> ts >> id >> k;

			CustomerType custType = (typ == 'E') ? CustomerType::EXPRESS : CustomerType::REGULAR;
			CartLine* cart = (k > 0) ? new CartLine[k] : nullptr;

			for (int j = 0; j < k; j++)
			{
				in >> cart[j].productId >> cart[j].requestedQty;
				cart[j].acceptedQty = 0;
				cart[j].unitPrice = 0;
			}

			Customer* c = new Customer(id, custType, ts, cart, k);
			ev = new CheckInEvent(ts, c);
			break;
		}
		case 'L': 
		{
			int ts = 0, id = 0;
			in >> ts >> id;
			ev = new LeaveEvent(ts, id);
			break;
		}
		case 'U':
		{
			int ts = 0, id = 0;
			in >> ts >> id;
			ev = new UrgentEvent(ts, id);
			break;
		}
		case 'A': 
		{
			int ts = 0, pid = 0, price = 0, stock = 0;
			string name, category;
			in >> ts >> pid >> name >> category >> price >> stock;
			ev = new AddProductEvent(ts, new Product(pid, name, category, price, stock));
			break;
		}
		case 'D': 
		{
			int ts = 0, pid = 0;
			in >> ts >> pid;
			ev = new RemoveProductEvent(ts, pid);
			break;
		}
		case 'M': 
		{
			int ts = 0, pid = 0, price = 0, stock = 0;
			in >> ts >> pid >> price >> stock;
			ev = new UpdateProductEvent(ts, pid, price, stock);
			break;
		}
		case 'R': 
		{
			int ts = 0, pid = 0, qty = 0;
			in >> ts >> pid >> qty;
			ev = new RestockEvent(ts, pid, qty);
			break;
		}
		case 'F': 
		{
			int ts = 0, pid = 0;
			in >> ts >> pid;
			ev = new FindByIdEvent(ts, pid);
			break;
		}
		case 'G': 
		{
			int ts = 0;
			string name;
			in >> ts >> name;
			ev = new FindByNameEvent(ts, name);
			break;
		}
		case 'O':
		{
			int ts = 0;
			char keyChar, orderChar;
			in >> ts >> keyChar >> orderChar;

			SortKey key = (keyChar == 'P') ? SortKey::PRICE : SortKey::STOCK;
			SortOrder order = (orderChar == 'A') ? SortOrder::ASCENDING : SortOrder::DESCENDING;
			ev = new SortReportEvent(ts, key, order);
			break;
		}
		case 'Z':
		{
			int ts = 0;
			in >> ts;
			ev = new UndoEvent(ts);
			break;
		}
		}

		if (ev)
			sm.addEvent(ev);
	}

	return true;
}


bool FileIO::writeOutput(const string& fileName, Supermarket& sm)
{
	ofstream out(fileName);
	if (!out)
		return false;

	// TODO:
	// 1. "FT ID CT WT ST ITEMS TOTAL STATUS" + one line per done customer
	// 2. "--- Operations Log ---"
	// 3. sort reports
	// 4. "--- Statistics ---"
	return true;
}
