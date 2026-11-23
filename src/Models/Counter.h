#pragma once
#include "../Defs.h"
#include "../DataStructures/LinkedQueue.h"

class Customer;

// A checkout counter with its own FIFO queue of Regular customers.
class Counter
{
private:
	int id;                     // counter number (1..N)
	CounterType type;
	CounterStatus status;
	int openTime;
	int breakAfter;             // customers served before a break
	int breakDuration;

	int servedSinceBreak;
	int totalServed;
	int busyUntil;              // finish time of the current customer
	int breakEndTime;
	Customer* currentCustomer;  // nullptr when not busy

	LinkedQueue<Customer*> queue;   // waiting Regular customers

public:
	Counter(int id, CounterType type, int openTime, int breakAfter, int breakDuration);

	int getId() const;
	CounterType getType() const;
	CounterStatus getStatus() const;
	int getOpenTime() const;
	int getBusyUntil() const;
	int getBreakEndTime() const;
	Customer* getCurrentCustomer() const;
	LinkedQueue<Customer*>& getQueue();

	bool isAvailable() const;   // open, not busy, not on break
	int getLoad() const;        // queue size + (1 if busy or on break)

	void open();
	void startService(Customer* c, int finishTime);
	Customer* finishService();  // returns the finished customer, frees the counter
	bool needsBreak() const;    // reached Break After
	void startBreak(int currentTime);
	void endBreak();
};
