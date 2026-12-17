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

// Deletes every object exactly once. The queues/stack/trees only hold POINTERS,
// so each object is deleted through the ONE list that owns it:
//   counters -> counters array, products -> catalogue, customers -> customers tree
//   (every checked-in customer is there: waiting, done, left, unserved or undone),
//   transactions -> history, events not executed yet -> events.
// The lists' own destructors then free their nodes.
Supermarket::~Supermarket()
{
	// 1. Counters, then the array that holds them
	for (int i = 0; i < counterCount; i++)
		delete counters[i];
	delete[] counters;

	// 2. Products
	int n = catalogue.getCount();
	if (n > 0)
	{
		Product** products = new Product*[n];
		catalogue.toArray(products);
		for (int i = 0; i < n; i++)
			delete products[i];
		delete[] products;
	}

	// 3. Customers (each one also deletes its own cart)
	n = customers.getCount();
	if (n > 0)
	{
		Customer** all = new Customer*[n];
		customers.toArray(all);
		for (int i = 0; i < n; i++)
			delete all[i];
		delete[] all;
	}

	// 4. Transactions that were not undone
	Transaction* tx = nullptr;
	while (history.pop(tx))
		delete tx;

	// 5. Events that never ran (only if simulate() was not run to the end)
	Event* ev = nullptr;
	while (events.dequeue(ev))
		delete ev;

	if (distanceMatrix != nullptr)
	{
		for (int i = 0; i < counterCount; ++i)
			delete[] distanceMatrix[i];
		delete[] distanceMatrix;
		distanceMatrix = nullptr;
	}
}

// ================= entry points =================

bool Supermarket::loadInput(const string& fileName)
{
	return FileIO::loadInput(fileName, *this);
}

void Supermarket::simulate()
{
	while (!isFinished())
		step();
}

// One time step. The order of the 5 phases is the same as before; the displays
// call this once per step so they can draw the state between two steps.
void Supermarket::step()
{
	finishServices();
	endBreaksAndOpenCounters();
	executeEvents();
	autoEscalate();
	assignCounters();
	// Bonus 3: AFTER assignCounters, so a counter that is still free has an empty queue
	// and no Express customer is waiting (switching never jumps ahead of anyone).
	SwitchLanes();
	currentTime++;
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

		if (ctr->getStatus() == CounterStatus::NOT_OPEN &&
			ctr->getOpenTime() <= currentTime)
		{
			ctr->open();
		}
		else if (ctr->getStatus() == CounterStatus::ON_BREAK &&
			ctr->getBreakEndTime() <= currentTime)
		{
			ctr->endBreak();
		}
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

		if (c != nullptr)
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

bool Supermarket::startService(Customer* c, Counter* counter, int walkingtime)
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
	int effectiveStartTime = currentTime + walkingtime;
	int finishTime = effectiveStartTime + serviceTime;

	c->setServiceInfo(counter->getId(), effectiveStartTime, serviceTime, totalAcceptedItems, billTotal);
	c->setStatus(CustomerStatus::IN_SERVICE);
	counter->startService(c, finishTime);
	return true;
}

// Express priority: PriQueue serves the BIGGEST number first, so we return minus a "score".
// Rule: first come, first served (earlier check-in first).
//       If two customers checked in at the SAME time, the one with fewer items goes first.
// TIME_WEIGHT is bigger than any item count, so 1 time step always matters more than the items:
// the items only decide between customers with the same check-in time.
// No starvation: nobody who checks in later can ever pass a waiting customer, whatever its cart size.
// An escalated customer keeps its original check-in time and number of items.
int Supermarket::computePriority(Customer* c) const
{
	const int TIME_WEIGHT = 1000;

	int items = c->getRequestedItems();
	if (items > TIME_WEIGHT - 1)
		items = TIME_WEIGHT - 1;     // shortcut: carts of 1000+ items tie with each other, raise TIME_WEIGHT if carts get that big

	int score = TIME_WEIGHT * c->getCheckInTime() + items;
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

// Adds one line to the Operations Log, starting with the current time: "[t=5] ADD 106 Cheese -> OK"
void Supermarket::log(const string& line)
{
	operationsLog.enqueue("[t=" + to_string(currentTime) + "] " + line);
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
	c->setJoinQueueTime(currentTime);

	Counter* ctr = chooseQueueFor(c);

	if (ctr == nullptr)
	{
		// Design decision: no counter is open yet, so the customer waits until one opens.
		// This time counts in its waiting time (WT starts at check-in).
		waitingForCounter.enqueue(c);
		return;
	}

	ctr->getQueue().enqueue(c);
}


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
		log("ADD " + to_string(p->getId()) + " " + p->getName() + " -> REJECTED (invalid price or stock)");

		delete p;
		return;
	}

	if (!catalogue.insert(p->getId(), p)) {
		log("ADD " + to_string(p->getId()) + " " + p->getName() + " -> REJECTED (product ID already exists)");
		delete p;
		return;
	}

	log("ADD " + to_string(p->getId()) + " " + p->getName() + " -> OK");
}

void Supermarket::removeProduct(int productId)
{
	Product* p = nullptr;

	if (!catalogue.remove(productId, p)) {
		log("REMOVE " + to_string(productId) + " -> REJECTED (product not found)");

		return;
	}

	log("REMOVE " + to_string(productId) + " " + p->getName() + " -> OK");

	delete p;
}

void Supermarket::updateProduct(int productId, int newPrice, int newStock)
{
	Product* p = nullptr;

	if (!catalogue.find(productId, p))
	{
		log("UPDATE " + to_string(productId) + " -> REJECTED (product not found)");

		return;
	}

	if (newPrice <= 0 || newStock < 0) {
		log("UPDATE " + to_string(productId) + " price=" + to_string(newPrice) + " stock=" + to_string(newStock) + " -> REJECTED (invalid price or stock)");

		return;
	}
	p->setUnitPrice(newPrice);
	p->setStock(newStock);

	log("UPDATE " + to_string(productId) + " price=" + to_string(newPrice) + " stock=" + to_string(newStock) + " -> OK");
}

void Supermarket::restockProduct(int productId, int quantity)
{
	Product* p = nullptr;

	if (!catalogue.find(productId, p))
	{
		log("RESTOCK " + to_string(productId) + " +" + to_string(quantity) + " -> REJECTED (product not found)");

		return;
	}

	if (quantity <= 0 || p->getStock() > INT_MAX - quantity) {
		log("RESTOCK " + to_string(productId) + " +" + to_string(quantity) + " -> REJECTED (invalid quantity)");

		return;
	}
	p->addStock(quantity);

	log("RESTOCK " + to_string(productId) + " +" + to_string(quantity) + " -> OK (stock " + to_string(p->getStock()) + ")");
}

void Supermarket::findProductById(int productId)
{
	Product* p = nullptr;

	if (!catalogue.find(productId, p)) {
		log("FIND " + to_string(productId) + " -> NOT FOUND");

		return;
	}

	ostringstream message;

	message << "FIND " << productId << " -> " << p->getName() << " " << p->getCategory() << " price=" << p->getUnitPrice() << " stock=" << p->getStock();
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

			if (matches > 0)
				result << ", ";
			result << p->getId() << " " << p->getCategory() << " price=" << p->getUnitPrice() << " stock=" << p->getStock();

			matches++;
		}
	}

	if (matches == 0) {
		log("FIND NAME " + name + " -> NOT FOUND");
	}
	else {
		log("FIND NAME " + name + " -> " + result.str());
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

	log("SORT " + keyName + " " + orderName + " -> OK (see Sort Report)");

	
	delete[] products;
}


// ================= transactions =================

void Supermarket::undoLastTransaction()
{
	if (history.isEmpty())
	{
		log("UNDO -> IGNORED (history is empty)");
		return;
	}

	Transaction* tx = nullptr;
	history.pop(tx);
	if (tx == nullptr)
		return;

	Customer* customer = tx->getCustomer();
	int customerId = (customer != nullptr) ? customer->getId() : -1;
	string discarded;   // products that no longer exist: their units are thrown away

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
					else
					{
						discarded += " " + to_string(cart[i].acceptedQty) + " x " + to_string(cart[i].productId) + ",";
					}
				}
			}
		}

		customer->setStatus(CustomerStatus::UNDONE);
	}

	stats.transactionsUndone++;
	stats.revenue -= tx->getBillTotal();

	log("UNDO T" + to_string(tx->getNumber()) + " (customer " + to_string(customerId) + ") -> OK (refund "
		+ to_string(tx->getBillTotal()) + ")");
	if (!discarded.empty())
	{
		discarded.pop_back();   // remove the last ","
		log("UNDO T" + to_string(tx->getNumber()) + " -> discarded units of removed products:" + discarded);
	}

	delete tx;
}

// ================= Bonus 3: Smart Lane Switching =================
// Distance table: an N x N 2D array (int**), distanceMatrix[i][j] = walking distance
// from counter i+1 to counter j+1. Reading one distance is O(1).

// Nearest available (open, free) counter to "source". One pass over the counters: O(N).
// Ties: Standard before Express (same preference as choosing a queue), then the lower number.
Counter* Supermarket::FindNearestAvailableCounter(Counter* source) const
{
	if (distanceMatrix == nullptr ||
		source == nullptr ||
		counters == nullptr ||
		counterCount <= 0)
	{
		return nullptr;
	}

	int sourceIndex = source->getId() - 1;

	if (sourceIndex < 0 || sourceIndex >= counterCount)
		return nullptr;

	Counter* best = nullptr;
	int bestDistance = INT_MAX;

	for (int i = 0; i < counterCount; ++i)
	{
		Counter* candidate = counters[i];

		if (candidate == nullptr || candidate == source)
			continue;

		if (!candidate->isAvailable())
			continue;

		int distance = distanceMatrix[sourceIndex][i];

		if (distance < 0)
			continue;

		if (best == nullptr || distance < bestDistance)
		{
			best = candidate;
			bestDistance = distance;
		}
		else if (distance == bestDistance)
		{
			if (candidate->getType() == CounterType::STANDARD &&
				best->getType() != CounterType::STANDARD)
			{
				best = candidate;
			}
			else if (candidate->getType() == best->getType() &&
				candidate->getId() < best->getId())
			{
				best = candidate;
			}
		}
	}

	return best;
}

// Runs once per time step, after assignCounters (see step()).
// A waiting Regular customer (not escalated) who has waited MORE than switchThreshold
// moves to the nearest free counter. The walking time (= distance) is added to its
// waiting time: service starts at currentTime + walk, so FT = CT + WT + ST still holds.
// Cost: for each waiting customer one O(N) search -> O(Q * N) per step (Q = waiting customers).
void Supermarket::SwitchLanes()
{
	if (!switchMode ||
		distanceMatrix == nullptr ||
		counters == nullptr ||
		counterCount <= 0)
	{
		return;
	}

	for (int i = 0; i < counterCount; ++i)
	{
		Counter* source = counters[i];

		if (source == nullptr)
			continue;

		int sourceIndex = source->getId() - 1;

		if (sourceIndex < 0 || sourceIndex >= counterCount)
			continue;

		LinkedQueue<Customer*>& q = source->getQueue();

		int count = q.getCount();

		if (count == 0)
			continue;

		// Copy the queue first, because switching removes customers from it while we loop
		Customer** customerSnapshot = new Customer * [count];

		q.toArray(customerSnapshot);

		for (int j = 0; j < count; ++j)
		{
			Customer* c = customerSnapshot[j];

			if (c == nullptr)
				continue;

			if (c->getStatus() != CustomerStatus::WAITING ||
				c->getType() != CustomerType::REGULAR ||
				c->isEscalated())
			{
				continue;
			}

			int waitingTime = currentTime - c->getJoinQueueTime();

			if (waitingTime <= switchThreshold)
				continue;

			Counter* target = FindNearestAvailableCounter(source);

			if (target == nullptr)
				continue;

			int targetIndex = target->getId() - 1;

			if (targetIndex < 0 || targetIndex >= counterCount)
				continue;

			int walkingTime = distanceMatrix[sourceIndex][targetIndex];

			if (walkingTime < 0)
				continue;

			if (!removeFromRegularQueues(c))
				continue;

			log("SWITCH " + to_string(c->getId()) + " from C" + to_string(source->getId()) +
				" to C" + to_string(target->getId()) + " (walk=" + to_string(walkingTime) + ")");

			startService(c, target, walkingTime);
		}

		delete[] customerSnapshot;
	}
}


// Called by FileIO after reading the distance table. The Supermarket now owns "distances"
// and deletes it in the destructor.
void Supermarket::setSwitchSettings(bool enabled, int threshold, int** distances) {
	switchMode = enabled;
	switchThreshold = threshold;
	distanceMatrix = distances;
}

// Called by main after the user's choice: switching works only in Switch mode AND with a table.
void Supermarket::setSwitchMode(bool on)
{
	switchMode = on && distanceMatrix != nullptr;
}

bool Supermarket::isSwitchMode() const { return switchMode; }


int Supermarket::getCounterCount() const { return counterCount; }
Counter* Supermarket::getCounter(int index) const { return counters[index]; }
LinkedQueue<Customer*>& Supermarket::getDoneCustomers() { return doneCustomers; }
LinkedQueue<string>& Supermarket::getOperationsLog() { return operationsLog; }
LinkedQueue<string>& Supermarket::getSortReports() { return sortReports; }
BSTree<Product*>& Supermarket::getCatalogue() { return catalogue; }
const Statistics& Supermarket::getStatistics() const { return stats; }

int Supermarket::getLastStepTime() const { return currentTime - 1; } // step() moves the clock forward at its end
const PriQueue<Customer*>& Supermarket::getExpressQueue() const { return expressQueue; }
const LinkedQueue<Customer*>& Supermarket::getWaitingForCounter() const { return waitingForCounter; }
const LinkedStack<Transaction*>& Supermarket::getHistory() const { return history; }
