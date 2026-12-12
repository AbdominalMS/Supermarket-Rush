#pragma once
#include <string>
using namespace std;
#include "../Defs.h"
#include "../DataStructures/LinkedQueue.h"
#include "../DataStructures/LinkedStack.h"
#include "../DataStructures/PriQueue.h"
#include "../DataStructures/BSTree.h"

class Product;
class Customer;
class Counter;
class Transaction;
class Event;

// The simulation engine. Owns every list; file reading/writing lives in FileIO.
class Supermarket
{
private:
	// ---- utilities from the input file ----
	int payDuration = 0;          // PAY
	int bagDuration = 0;          // BAG
	int expressPerItem = 0;       // PE
	int standardPerItem = 0;      // PS
	int autoEscalationLimit = 0;  // AutoE

	// ---- lists ----
	Counter** counters = nullptr;          // fixed size N, index i -> counter i+1
	int counterCount = 0;
	BSTree<Product*> catalogue;           // key = product ID
	BSTree<Customer*> customers;          // key = customer ID, owns all customers (lookup for L / U)
	LinkedQueue<Event*> events;            // already sorted by timestamp in the file
	PriQueue<Customer*> expressQueue;      // store-wide Express priority queue
	LinkedQueue<Customer*> doneCustomers;  // keep ordered by (FT, items, ID) for the output
	LinkedStack<Transaction*> history;     // Undo pops the latest transaction
	LinkedQueue<Customer*> waitingForCounter; // Regular customers who checked in while NO counter was open yet

	// ---- output buffers (written after the customer lines) ----
	LinkedQueue<string> operationsLog;
	LinkedQueue<string> sortReports;

	Statistics stats;
	int currentTime = 0;
	int nextTransactionNumber = 1;

	// ---- one time step, in the order required by the statement ----
	void finishServices();          // 1. finish services, create transactions, start breaks
	void endBreaksAndOpenCounters();// 2.
	void executeEvents();           // 3. all events with timestamp == currentTime
	void autoEscalate();            // 4. Regular customers waiting more than AutoE
	void assignCounters();          // 5. Express first, then Regular

	// ---- helpers ----
	bool isFinished() const;                        // no events left, nobody waiting or in service
	Counter* chooseQueueFor(Customer* c) const;     // smallest load, Standard before Express, then lower number
	bool startService(Customer* c, Counter* counter); // deduct stock, compute ST & bill; false if nothing accepted
	int computePriority(Customer* c) const;         // Express priority equation (document your weights!)
	bool removeFromRegularQueues(Customer* c);      // takes a waiting Regular customer out of whatever queue holds it
	void log(const string& line);

public:
	Supermarket();
	~Supermarket();
	Supermarket(const Supermarket&) = delete;
	Supermarket& operator=(const Supermarket&) = delete;

	// ---- entry points used by main ----
	bool loadInput(const string& fileName);
	void simulate();
	bool writeOutput(const string& fileName);

	// ---- setup (called by the loader) ----
	void setUtilities(int pay, int bag, int pe, int ps, int autoE);
	void setCounters(Counter** counters, int count);
	bool addInitialProduct(Product* p);
	void addEvent(Event* e);

	// ---- customer operations (called by events) ----
	void checkIn(Customer* c);
	void customerLeave(int customerId);
	void escalateCustomer(int customerId, bool automatic);

	// ---- product operations (called by events) ----
	void addProduct(Product* p);
	void removeProduct(int productId);
	void updateProduct(int productId, int newPrice, int newStock);
	void restockProduct(int productId, int quantity);
	void findProductById(int productId);
	void findProductByName(const string& name);
	void sortReport(SortKey key, SortOrder order);

	// ---- transactions ----
	void undoLastTransaction();

	// ---- read access for the output writer ----
	int getCounterCount() const;
	Counter* getCounter(int index) const;
	LinkedQueue<Customer*>& getDoneCustomers();
	LinkedQueue<string>& getOperationsLog();
	LinkedQueue<string>& getSortReports();
	BSTree<Product*>& getCatalogue();
	const Statistics& getStatistics() const;
};
