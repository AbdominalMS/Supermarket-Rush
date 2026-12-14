#include "FileIO.h"
#include <fstream>
#include <iomanip>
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


static const char* customerStatusToString(CustomerStatus status)
{
	switch (status)
	{
	case CustomerStatus::WAITING:    return "WAITING";
	case CustomerStatus::IN_SERVICE: return "IN_SERVICE";
	case CustomerStatus::DONE:       return "DONE";
	case CustomerStatus::LEFT:       return "LEFT";
	case CustomerStatus::UNSERVED:   return "UNSERVED";
	case CustomerStatus::UNDONE:     return "UNDONE";
	default:                         return "UNKNOWN";
	}
}

template <typename T, typename Fn>
static void forEachInQueue(LinkedQueue<T>& q, Fn visit)
{
	int n = q.getCount();
	for (int i = 0; i < n; i++)
	{
		T item{};
		if (q.dequeue(item))
		{
			visit(item);
			q.enqueue(item);
		}
	}
}

bool FileIO::writeOutput(const string& fileName, Supermarket& sm)
{
	ofstream out(fileName);
	if (!out)
		return false;

	// 1. Customer summary lines
	out << "FT ID CT WT ST ITEMS TOTAL STATUS\n";
	forEachInQueue(sm.getDoneCustomers(), [&](Customer* c)
	{
		if (c == nullptr)
			return;

		out << c->getFinishTime() << ' '
			<< c->getId() << ' '
			<< c->getCheckInTime() << ' '
			<< c->getWaitingTime() << ' '
			<< c->getServiceTime() << ' '
			<< c->getAcceptedItems() << ' '
			<< c->getBillTotal() << ' '
			<< customerStatusToString(c->getStatus()) << '\n';
	});

	// 2. Operations log
	out << "--- Operations Log ---\n";
	forEachInQueue(sm.getOperationsLog(), [&](const string& line)
	{
		out << line << '\n';
	});

	// 3. Sort reports
	forEachInQueue(sm.getSortReports(), [&](const string& report)
	{
		out << report << '\n';
	});

	// 4. Statistics
	const Statistics& stats = sm.getStatistics();

	int totalCounters = sm.getCounterCount();
	int expressCounters = 0;
	int standardCounters = 0;
	for (int i = 0; i < totalCounters; i++)
	{
		Counter* counter = sm.getCounter(i);
		if (counter == nullptr)
			continue;

		if (counter->getType() == CounterType::EXPRESS)
			expressCounters++;
		else
			standardCounters++;
	}

	double avgWait = (stats.served > 0)
		? static_cast<double>(stats.totalWaitTime) / stats.served
		: 0.0;
	double avgService = (stats.served > 0)
		? static_cast<double>(stats.totalServiceTime) / stats.served
		: 0.0;
	double autoEscalatedPct = (stats.totalCustomers > 0)
		? (static_cast<double>(stats.autoEscalated) * 100.0) / stats.totalCustomers
		: 0.0;

	int zeroStockProducts = 0;
	HashTable<Product*>& catalogue = sm.getCatalogue();
	int productCount = catalogue.getCount();
	if (productCount > 0)
	{
		Product** products = new Product*[productCount];
		catalogue.toArray(products);
		for (int i = 0; i < productCount; i++)
		{
			if (products[i] != nullptr && products[i]->getStock() == 0)
				zeroStockProducts++;
		}
		delete[] products;
	}

	out << "--- Statistics ---\n";
	out << fixed << setprecision(2);
	out << "Total Customers: " << stats.totalCustomers
		<< " (Regular: " << stats.regularCustomers
		<< ", Express: " << stats.expressCustomers << ")\n";
	out << "Customers Served: " << stats.served
		<< ", Unserved: " << stats.unserved
		<< ", Left: " << stats.left << '\n';
	out << "Counters: " << totalCounters
		<< " (Express: " << expressCounters
		<< ", Standard: " << standardCounters << ")\n";
	out << "Average Waiting Time: " << avgWait
		<< ", Average Service Time: " << avgService << '\n';
	out << "Auto-Escalated Customers: " << autoEscalatedPct << "%\n";
	out << "Transactions Created: " << stats.transactionsCreated
		<< ", Undone: " << stats.transactionsUndone
		<< ", Remaining Revenue: " << stats.revenue << '\n';
	out << "Rejected Units: " << stats.rejectedUnits
		<< ", Products with Zero Stock: " << zeroStockProducts << '\n';

	return true;
}
