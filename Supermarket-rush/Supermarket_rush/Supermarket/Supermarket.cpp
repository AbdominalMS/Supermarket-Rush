#include <iostream>
#include<sstream>
#include<climits>
#include<string>
#include "Supermarket.h"
#include "FileIO.h"
#include "../Models/Product.h"
#include "../Models/Customer.h"
#include "../Models/Counter.h"
#include "../Models/Transaction.h"
#include "../Events/Event.h"
#include "../DataStructures/Sorting.h"

namespace
{
	bool doneCustomerBefore(Customer* const& a, Customer* const& b)
	{
		if (a->getFinishTime() != b->getFinishTime())
			return a->getFinishTime() < b->getFinishTime();
		if (a->getAcceptedItems() != b->getAcceptedItems())
			return a->getAcceptedItems() < b->getAcceptedItems();
		return a->getId() < b->getId();
	}

	void insertDoneCustomerSorted(LinkedQueue<Customer*>& doneCustomers, Customer* c)
	{
		if (c == nullptr)
			return;

		int n = doneCustomers.getCount();
		bool inserted = false;
		for (int i = 0; i < n; ++i)
		{
			Customer* existing = nullptr;
			doneCustomers.dequeue(existing);
			if (!inserted && existing != nullptr && doneCustomerBefore(c, existing))
			{
				doneCustomers.enqueue(c);
				inserted = true;
			}
			if (existing != nullptr)
				doneCustomers.enqueue(existing);
		}
		if (!inserted)
			doneCustomers.enqueue(c);
	}

	Counter* findAvailableCounterForExpress(Counter* const* counters, int counterCount)
	{
		if (counters == nullptr)
			return nullptr;

		Counter* best = nullptr;
		for (int i = 0; i < counterCount; ++i)
		{
			Counter* ctr = counters[i];
			if (ctr == nullptr || !ctr->isAvailable())
				continue;

			if (best == nullptr)
			{
				best = ctr;
				continue;
			}

			bool ctrIsExpress = (ctr->getType() == CounterType::EXPRESS);
			bool bestIsExpress = (best->getType() == CounterType::EXPRESS);
			if (ctrIsExpress != bestIsExpress)
			{
				if (ctrIsExpress)
					best = ctr;
			}
			else if (ctr->getLoad() != best->getLoad())
			{
				if (ctr->getLoad() < best->getLoad())
					best = ctr;
			}
			else if (ctr->getId() < best->getId())
			{
				best = ctr;
			}
		}
		return best;
	}
}

Supermarket::Supermarket()
{


}

Supermarket::~Supermarket()
{
	// TODO: delete every Counter, Product, Customer, Transaction and Event exactly once
}

// ================= entry points =================

bool Supermarket::loadInput(const string& fileName)
{
	return FileIO::loadInput(fileName, *this);
}

void Supermarket::simulate()
{
	while (!isFinished())
	{
		finishServices();
		endBreaksAndOpenCounters();
		executeEvents();
		autoEscalate();
		assignCounters();
		currentTime++;
	}
}

bool Supermarket::writeOutput(const string& fileName)
{
	return FileIO::writeOutput(fileName, *this);
}

// ================= setup =================

void Supermarket::setUtilities(int pay, int bag, int pe, int ps, int autoE)
{
	payDuration = pay;
	bagDuration = bag;
	expressPerItem = pe;
	standardPerItem = ps;
	autoEscalationLimit = autoE;
}

void Supermarket::setCounters(Counter** counterArray, int count)
{
	counters = counterArray;
	counterCount = count;
}

bool Supermarket::addInitialProduct(Product* p)
{
	
	if (p == nullptr)
		return false;

	if (p->getUnitPrice() <= 0 || p->getStock() < 0)
		return false;
	return catalogue.insert(p->getId(), p);
}

void Supermarket::addEvent(Event* e)
{
	// TODO
}

// ================= time step =================

void Supermarket::finishServices()
{
	if (counters == nullptr)
		return;

	for (int i = 0; i < counterCount; ++i)
	{
		Counter* ctr = counters[i];
		if (ctr == nullptr)
			continue;

		if (ctr->getStatus() == CounterStatus::BUSY && ctr->getBusyUntil() <= currentTime)
		{
			int finishTime = ctr->getBusyUntil();
			Customer* c = ctr->finishService();
			if (c != nullptr)
			{
				c->setStatus(CustomerStatus::DONE);
				Transaction* tx = new Transaction(nextTransactionNumber++, c, ctr->getId(), finishTime, c->getBillTotal());
				history.push(tx);

				stats.served++;
				stats.transactionsCreated++;
				stats.totalWaitTime += c->getWaitingTime();
				stats.totalServiceTime += c->getServiceTime();
				stats.revenue += c->getBillTotal();

				insertDoneCustomerSorted(doneCustomers, c);
			}

			if (ctr->needsBreak())
				ctr->startBreak(currentTime);
		}
	}
}

void Supermarket::endBreaksAndOpenCounters()
{
	if (counters == nullptr)
		return;

	for (int i = 0; i < counterCount; ++i)
	{
		Counter* ctr = counters[i];
		if (ctr == nullptr)
			continue;

		if (ctr->getStatus() == CounterStatus::NOT_OPEN && ctr->getOpenTime() <= currentTime)
			ctr->open();
		else if (ctr->getStatus() == CounterStatus::ON_BREAK && ctr->getBreakEndTime() <= currentTime)
			ctr->endBreak();
	}
}

void Supermarket::executeEvents()
{
	Event* ev = nullptr;
	while (events.peek(ev))
	{
		if (ev == nullptr)
		{
			events.dequeue(ev);
			continue;
		}
		if (ev->getTimestamp() > currentTime)
			break;

		events.dequeue(ev);
		ev->execute(this);
		delete ev;
	}
}

void Supermarket::autoEscalate()
{
	if (counters == nullptr)
		return;

	for (int i = 0; i < counterCount; ++i)
	{
		Counter* ctr = counters[i];
		if (ctr == nullptr)
			continue;

		LinkedQueue<Customer*>& q = ctr->getQueue();
		int qCount = q.getCount();
		for (int j = 0; j < qCount; ++j)
		{
			Customer* c = nullptr;
			q.dequeue(c);
			if (c == nullptr)
				continue;

			bool shouldEscalate = (c->getType() == CustomerType::REGULAR)
				&& !c->isEscalated()
				&& (c->getStatus() == CustomerStatus::WAITING)
				&& (currentTime - c->getJoinQueueTime() > autoEscalationLimit);

			if (shouldEscalate)
			{
				c->escalate(true);
				stats.autoEscalated++;
				expressQueue.enqueue(c, computePriority(c));
			}
			else
			{
				q.enqueue(c);
			}
		}
	}
}

void Supermarket::assignCounters()
{
	if (counters == nullptr)
		return;

	// Express queue has priority over Regular counter queues.
	while (!expressQueue.isEmpty())
	{
		Counter* target = findAvailableCounterForExpress(counters, counterCount);
		if (target == nullptr)
			break;

		Customer* c = nullptr;
		int pri = 0;
		expressQueue.dequeue(c, pri);
		if (c == nullptr || c->getStatus() != CustomerStatus::WAITING)
			continue;

		startService(c, target);
	}

	// Regular customers wait in their assigned counter's FIFO queue.
	for (int i = 0; i < counterCount; ++i)
	{
		Counter* ctr = counters[i];
		if (ctr == nullptr)
			continue;

		while (ctr->isAvailable() && !ctr->getQueue().isEmpty())
		{
			Customer* c = nullptr;
			ctr->getQueue().dequeue(c);
			if (c == nullptr || c->getStatus() != CustomerStatus::WAITING)
				continue;

			startService(c, ctr);
		}
	}
}

// ================= helpers =================

bool Supermarket::isFinished() const
{
	if (!events.isEmpty() || !expressQueue.isEmpty())
		return false;

	if (counters != nullptr)
	{
		for (int i = 0; i < counterCount; ++i)
		{
			Counter* ctr = counters[i];
			if (ctr == nullptr)
				continue;

			CounterStatus st = ctr->getStatus();
			if (st == CounterStatus::BUSY)
				return false;

			// getLoad() adds 1 when ON_BREAK; subtract it to check whether the FIFO queue has customers.
			int waitingCount = ctr->getLoad() - (st == CounterStatus::ON_BREAK ? 1 : 0);
			if (waitingCount > 0)
				return false;
		}
	}

	return true;
}

Counter* Supermarket::chooseQueueFor(Customer* c) const
{
	(void)c;
	if (counters == nullptr || counterCount <= 0)
		return nullptr;

	Counter* best = nullptr;
	for (int i = 0; i < counterCount; ++i)
	{
		Counter* ctr = counters[i];
		if (ctr == nullptr || ctr->getStatus() == CounterStatus::NOT_OPEN)
			continue;

		if (best == nullptr)
		{
			best = ctr;
			continue;
		}

		int ctrLoad = ctr->getLoad();
		int bestLoad = best->getLoad();
		if (ctrLoad != bestLoad)
		{
			if (ctrLoad < bestLoad)
				best = ctr;
		}
		else if (ctr->getType() != best->getType())
		{
			if (ctr->getType() == CounterType::STANDARD)
				best = ctr;
		}
		else if (ctr->getId() < best->getId())
		{
			best = ctr;
		}
	}
	return best;
}

bool Supermarket::startService(Customer* c, Counter* counter)
{
	if (c == nullptr || counter == nullptr)
		return false;

	CartLine* cart = c->getCart();
	int cartSize = c->getCartSize();
	int totalAcceptedItems = 0;
	int billTotal = 0;
	long long rejected = 0;

	for (int i = 0; i < cartSize; ++i)
	{
		CartLine& line = cart[i];
		if (line.requestedQty <= 0)
		{
			line.acceptedQty = 0;
			line.unitPrice = 0;
			continue;
		}

		Product* prod = nullptr;
		if (catalogue.find(line.productId, prod) && prod != nullptr)
		{
			int accepted = prod->takeStock(line.requestedQty);
			line.acceptedQty = accepted;
			line.unitPrice = prod->getUnitPrice();
			totalAcceptedItems += accepted;
			billTotal += accepted * line.unitPrice;
			if (line.requestedQty > accepted)
				rejected += (line.requestedQty - accepted);
		}
		else
		{
			line.acceptedQty = 0;
			line.unitPrice = 0;
			rejected += line.requestedQty;
		}
	}

	stats.rejectedUnits += rejected;

	if (totalAcceptedItems == 0)
	{
		c->setServiceInfo(-1, currentTime, 0, 0, 0);
		c->setStatus(CustomerStatus::UNSERVED);
		stats.unserved++;
		insertDoneCustomerSorted(doneCustomers, c);
		return false;
	}

	int perItem = (counter->getType() == CounterType::EXPRESS) ? expressPerItem : standardPerItem;
	int serviceTime = totalAcceptedItems * perItem + payDuration + bagDuration;
	int finishTime = currentTime + serviceTime;

	c->setServiceInfo(counter->getId(), currentTime, serviceTime, totalAcceptedItems, billTotal);
	c->setStatus(CustomerStatus::IN_SERVICE);
	counter->startService(c, finishTime);
	return true;
}

int Supermarket::computePriority(Customer* c) const
{
	// TODO
	return 0;
}

void Supermarket::log(const string& line)
{
	// TODO
}

// ================= customer operations =================

void Supermarket::checkIn(Customer* c)
{
	// TODO
}

void Supermarket::customerLeave(int customerId)
{
	// TODO
}

void Supermarket::escalateCustomer(int customerId, bool automatic)
{
	// TODO
}

// ================= product operations =================

void Supermarket::addProduct(Product* p)
{
	if (p == nullptr) return;

	if (p->getUnitPrice() <= 0 || p->getStock() < 0) {
		log("ADD" + to_string(p->getId()) + "-> Rejected: Invalid Product Data");

		delete p;
		return;
	}

	if (!catalogue.insert(p->getId(), p)) {
		log("ADD " + to_string(p->getId()) + "-> Rejected: Duplicate ID");
		delete p;
		return;
	}

	log("ADD " + to_string(p->getId()) + " " + p->getName() + " -> Done");
}

void Supermarket::removeProduct(int productId)
{
	Product* p = nullptr;

	if (!catalogue.remove(productId, p)) {
		log("REMOVE " + to_string(productId) + "-> REJECTED: PRODUCT NOT FOUND");

		return;
	}

	log("REMOVE " + to_string(productId) + "-> OK");

	delete p;
}

void Supermarket::updateProduct(int productId, int newPrice, int newStock)
{
	Product* p = nullptr;

	if (!catalogue.find(productId, p))
	{
		log("UPDATE " + to_string(productId) + " -> REJECTED: PRODUCT NOT FOUND");

		return;
	}

	if (newPrice <= 0 || newStock < 0) {
		log("UPDATE " + to_string(productId) + " -> REJECTED: INVALID PRICE OR STOCK");

		return;
	}
	p->setUnitPrice(newPrice);
	p->setStock(newStock);

	log("UPDATE: " + to_string(productId) + " PRICE = " + to_string(newPrice) + " STOCK = " + to_string(newStock) + " -> OK");
}

void Supermarket::restockProduct(int productId, int quantity)
{
	Product* p = nullptr;

	if (!catalogue.find(productId, p))
	{
		log("RESTOCK: " + to_string(productId) + " -> REJECTED: PRODUCT NOT FOUND");

		return;
	}

	if (quantity <= 0 || p->getStock() > INT_MAX - quantity) {
		log("RESTOCK: " + to_string(productId) + "-> REJECTED: invalid Quantity");

		return;
	}
	p->addStock(quantity);

	log("RESTOCK: " + to_string(productId) + " + " + to_string(quantity) + " -> OK");
}

void Supermarket::findProductById(int productId)
{
	Product* p = nullptr;

	if (!catalogue.find(productId, p)) {
		log("Find ID " + to_string(productId) + " -> Not Found");

		return;
	}

	ostringstream message;

	message << "Find ID " << productId << " -> " << p->getName() << " " << p->getCategory() << "  " << "price = " << p->getUnitPrice() << " " << "Stock = " << p->getStock();
	log(message.str());
}
// No function to get Name in Hash Tables
// pros should iterate through all products
void Supermarket::findProductByName(const string& name)
{
	int n = catalogue.getCount();

	Product** Products = (n > 0) ? new Product * [n] : nullptr;

	catalogue.toArray(Products);

	ostringstream result;

	int matches = 0;

	
	for (int i = 0; i < n; i++) {
		if (Products[i]->getName() == name) {
			Product* p = Products[i];

			result << p->getId() << " " << p->getName() << " " << p->getCategory() << " " << p->getUnitPrice() << " " << p->getStock() << " \n";

			matches++;
		}
	}

	if (matches == 0) {
		log("FIND NAME " + name + " -> NOT FOUND");
	}
	else {
		ostringstream message;

		message << "FIND NAME " << name << " ->" << matches << "match(es)\n" << result.str();
		log(message.str());
	}

	delete[] Products;
}


void Supermarket::sortReport(SortKey key, SortOrder order)
{
	
}

// ================= transactions =================

void Supermarket::undoLastTransaction()
{
	// TODO
}

// ================= getters =================

int Supermarket::getCounterCount() const { return counterCount; }
Counter* Supermarket::getCounter(int index) const { return counters[index]; }
LinkedQueue<Customer*>& Supermarket::getDoneCustomers() { return doneCustomers; }
LinkedQueue<string>& Supermarket::getOperationsLog() { return operationsLog; }
LinkedQueue<string>& Supermarket::getSortReports() { return sortReports; }
HashTable<Product*>& Supermarket::getCatalogue() { return catalogue; }
const Statistics& Supermarket::getStatistics() const { return stats; }
