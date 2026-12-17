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

	// -one time step
	void finishServices();          
	void endBreaksAndOpenCounters();
	void executeEvents();           // all events with timestamp == currentTime
	void autoEscalate();            // Regular customers waiting more than AutoE
	void assignCounters();          // Express first, then Regular

	Counter* chooseQueueFor(Customer* c) const;     // smallest load, Standard before Express, then lower number
	bool startService(Customer* c, Counter* counter, int walkingtime = 0); // deduct stock, compute ST & bill; false if nothing accepted
	int computePriority(Customer* c) const;         
	bool removeFromRegularQueues(Customer* c);      
	void log(const string& line);

	// Bonus 3: Smart Lane Switching
	bool switchMode = false;           // on only in Switch mode AND when the input has a distance table
	int switchThreshold = 3;           // a Regular customer may switch after waiting MORE than this
	int** distanceMatrix = nullptr;    // N x N walking distances between counters (owned here)
	void SwitchLanes();                // move long-waiting Regular customers to a free counter
	Counter* FindNearestAvailableCounter(Counter* source) const;   // O(N) search by distance

public:
	Supermarket();
	~Supermarket();
	Supermarket(const Supermarket&) = delete;
	Supermarket& operator=(const Supermarket&) = delete;

	// entry points used by main
	bool loadInput(const string& fileName);
	void simulate();                 // runs step() until isFinished() (Silent mode)
	void step();                     // runs ONE time step (used by Interactive mode and the GUI)
	bool isFinished() const;
	bool writeOutput(const string& fileName);

	void setUtilities(int pay, int bag, int pe, int ps, int autoE);
	void setCounters(Counter** counters, int count);
	bool addInitialProduct(Product* p);
	void addEvent(Event* e);

	// customer operations
	void checkIn(Customer* c);
	void customerLeave(int customerId);
	void escalateCustomer(int customerId, bool automatic);

	// product operations
	void addProduct(Product* p);
	void removeProduct(int productId);
	void updateProduct(int productId, int newPrice, int newStock);
	void restockProduct(int productId, int quantity);
	void findProductById(int productId);
	void findProductByName(const string& name);
	void sortReport(SortKey key, SortOrder order);

	void undoLastTransaction();

	// read access for the output
	int getCounterCount() const;
	Counter* getCounter(int index) const;
	LinkedQueue<Customer*>& getDoneCustomers();
	LinkedQueue<string>& getOperationsLog();
	LinkedQueue<string>& getSortReports();
	BSTree<Product*>& getCatalogue();
	const Statistics& getStatistics() const;

	// read access for the displays (Interactive console mode and GUI); they never change the lists
	int getLastStepTime() const;     // the time step that step() just simulated
	const PriQueue<Customer*>& getExpressQueue() const;
	const LinkedQueue<Customer*>& getWaitingForCounter() const;
	const LinkedStack<Transaction*>& getHistory() const;

	// Bonus 3: Smart Lane Switching
	void setSwitchSettings(bool enabled, int threshold, int** distances);   // used by FileIO
	void setSwitchMode(bool on);       // used by main (the user's Switch mode choice)
	bool isSwitchMode() const;
};
