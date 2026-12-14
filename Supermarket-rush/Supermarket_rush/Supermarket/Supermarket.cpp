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
	bool priceAscending(
		Product* const& a,
		Product* const& b)
	{
		if (a->getUnitPrice() != b->getUnitPrice())
			return a->getUnitPrice() < b->getUnitPrice();

		return a->getId() < b->getId();
	}

	bool priceDescending(
		Product* const& a,
		Product* const& b)
	{
		if (a->getUnitPrice() != b->getUnitPrice())
			return a->getUnitPrice() > b->getUnitPrice();

		return a->getId() < b->getId();
	}

	bool stockAscending(
		Product* const& a,
		Product* const& b)
	{
		if (a->getStock() != b->getStock())
			return a->getStock() < b->getStock();

		return a->getId() < b->getId();
	}

	bool stockDescending(
		Product* const& a,
		Product* const& b)
	{
		if (a->getStock() != b->getStock())
			return a->getStock() > b->getStock();

		return a->getId() < b->getId();
	}
}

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

// Called by the loader for every event line. The file is already sorted by time,
// so adding at the back keeps the queue in time order.
void Supermarket::addEvent(Event* e)
{
	if (e == nullptr)
		return;
	events.enqueue(e);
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

	// Regular customers who checked in while no counter was open join a queue now (in arrival order).
	// Their join time is NOT reset: their waiting time keeps counting from check-in.
	Customer* c = nullptr;
	while (waitingForCounter.peek(c))
	{
		Counter* ctr = chooseQueueFor(c);
		if (ctr == nullptr)
			break;                                   // still no open counter

		waitingForCounter.dequeue(c);
		ctr->getQueue().enqueue(c);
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
	if (!events.isEmpty() || !expressQueue.isEmpty() || !waitingForCounter.isEmpty())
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

// Express priority: PriQueue serves the BIGGEST number first.
// Earlier check-in and fewer items must give a bigger number, so we return minus a "score".
// Check-in time weighs twice as much as the items: a customer with a big cart is passed by
// small carts for a while, but every newcomer has a bigger check-in time, so after enough
// time all newcomers rank below it and it gets served (no starvation).
// An escalated customer keeps its original check-in time and number of items.
int Supermarket::computePriority(Customer* c) const
{
	const int TIME_WEIGHT = 2;
	const int ITEMS_WEIGHT = 1;

	int score = TIME_WEIGHT * c->getCheckInTime() + ITEMS_WEIGHT * c->getRequestedItems();
	return -score;
}

// Removes a Regular customer from the "waiting for a counter" list or from its counter's queue.
// Returns true if it was found in one of them.
bool Supermarket::removeFromRegularQueues(Customer* c)
{
	if (waitingForCounter.remove(c))
		return true;

	for (int i = 0; i < counterCount; i++)
	{
		if (counters[i] != nullptr && counters[i]->getQueue().remove(c))
			return true;
	}
	return false;
}

void Supermarket::log(const string& line)
{
	// TODO
}

// ================= customer operations =================

// C event: a customer arrives.
void Supermarket::checkIn(Customer* c)
{
	if (c == nullptr)
		return;

	// Remember the customer so L and U events can find it by ID
	customers.insert(c->getId(), c);

	stats.totalCustomers++;
	if (c->getType() == CustomerType::EXPRESS)
		stats.expressCustomers++;
	else
		stats.regularCustomers++;

	// Express customers go to the store-wide priority queue
	if (c->getType() == CustomerType::EXPRESS)
	{
		expressQueue.enqueue(c, computePriority(c));
		return;
	}

	// Regular customers join the queue of the least loaded open counter
	Counter* ctr = chooseQueueFor(c);
	if (ctr == nullptr)
	{
		// Design decision: no counter is open yet, so the customer waits until one opens.
		// This time counts in its waiting time (WT starts at check-in).
		waitingForCounter.enqueue(c);
		return;
	}

	ctr->getQueue().enqueue(c);
	c->setJoinQueueTime(currentTime);
}

// L event: a customer leaves before being served.
void Supermarket::customerLeave(int customerId)
{
	Customer* c = nullptr;
	if (!customers.find(customerId, c))
		return;                                      // unknown ID: ignore

	if (c->getStatus() != CustomerStatus::WAITING)
		return;                                      // already in service or done: ignore

	// Take it out of the queue it is waiting in
	if (!expressQueue.remove(c))
		removeFromRegularQueues(c);

	c->setStatus(CustomerStatus::LEFT);
	stats.left++;
}

// U event (automatic = false) or auto escalation (automatic = true):
// a waiting Regular customer moves to the Express priority queue.
void Supermarket::escalateCustomer(int customerId, bool automatic)
{
	Customer* c = nullptr;
	if (!customers.find(customerId, c))
		return;                                      // unknown ID: ignore

	if (c->getStatus() != CustomerStatus::WAITING)
		return;                                      // already in service or done: ignore
	if (c->getType() == CustomerType::EXPRESS || c->isEscalated())
		return;                                      // already Express: ignore

	removeFromRegularQueues(c);
	c->escalate(automatic);
	if (automatic)
		stats.autoEscalated++;

	expressQueue.enqueue(c, computePriority(c));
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
// The tree is keyed by ID, not by name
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



void Supermarket::sortReport(
	SortKey key,
	SortOrder order)
{
	int n = catalogue.getCount();

	Product** products =
		(n > 0) ? new Product * [n] : nullptr;

	// Copy pointers from the catalogue
	catalogue.toArray(products);

	// Select comparator
	bool (*comparator)(
		Product* const&,
		Product* const&
		);

	if (key == SortKey::PRICE)
	{
		comparator = (order == SortOrder::ASCENDING)
			? priceAscending
			: priceDescending;
	}
	else
	{
		comparator = (order == SortOrder::ASCENDING)
			? stockAscending
			: stockDescending;
	}

	sortArray<Product*>(products, n, comparator);

	
	ostringstream report;

	report << "--- Sort Report (t=" << currentTime << "): ";

	report << (key == SortKey::PRICE ? "price" : "stock");

	report << (order == SortOrder::ASCENDING
		? ", ascending ---\n"
		: ", descending ---\n");

	for (int i = 0; i < n; i++)
	{
		Product* p = products[i];

		report << p->getId() << " "
			<< p->getName() << " "
			<< p->getUnitPrice() << " "
			<< p->getStock() << "\n";
	}

	
	sortReports.enqueue(report.str());

	
	string keyName =
		(key == SortKey::PRICE) ? "price" : "stock";

	string orderName =
		(order == SortOrder::ASCENDING)
		? "ascending" : "descending";

	log("SORT " + keyName + " " + orderName + " -> OK");

	
	delete[] products;
}


// ================= transactions =================

void Supermarket::undoLastTransaction()
{
	if (history.isEmpty())
	{
		log("t=" + to_string(currentTime) + " UNDO ignored: no transactions in history");
		return;
	}

	Transaction* tx = nullptr;
	history.pop(tx);
	if (tx == nullptr)
		return;

	Customer* customer = tx->getCustomer();
	if (customer != nullptr)
	{
		CartLine* cart = customer->getCart();
		int cartSize = customer->getCartSize();

		if (cart != nullptr)
		{
			for (int i = 0; i < cartSize; i++)
			{
				if (cart[i].acceptedQty > 0)
				{
					Product* product = nullptr;
					if (catalogue.find(cart[i].productId, product) && product != nullptr)
					{
						product->addStock(cart[i].acceptedQty);
					}
				}
			}
		}

		customer->setStatus(CustomerStatus::UNDONE);
	}

	stats.transactionsUndone++;
	stats.revenue -= tx->getBillTotal();

	int customerId = (customer != nullptr) ? customer->getId() : -1;
	log("t=" + to_string(currentTime) + " UNDO Transaction #" + to_string(tx->getNumber())
		+ " Customer " + to_string(customerId) + " Refund " + to_string(tx->getBillTotal()));

	delete tx;
}

// ================= getters =================

int Supermarket::getCounterCount() const { return counterCount; }
Counter* Supermarket::getCounter(int index) const { return counters[index]; }
LinkedQueue<Customer*>& Supermarket::getDoneCustomers() { return doneCustomers; }
LinkedQueue<string>& Supermarket::getOperationsLog() { return operationsLog; }
LinkedQueue<string>& Supermarket::getSortReports() { return sortReports; }
BSTree<Product*>& Supermarket::getCatalogue() { return catalogue; }
const Statistics& Supermarket::getStatistics() const { return stats; }
