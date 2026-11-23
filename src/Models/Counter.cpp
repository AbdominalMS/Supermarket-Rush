#include "Counter.h"
#include "Customer.h"

Counter::Counter(int id, CounterType type, int openTime, int breakAfter, int breakDuration)
	: id(id), type(type), status(CounterStatus::NOT_OPEN), openTime(openTime),
	  breakAfter(breakAfter), breakDuration(breakDuration),
	  servedSinceBreak(0), totalServed(0), busyUntil(0), breakEndTime(0), currentCustomer(nullptr)
{
}

int Counter::getId() const { return id; }
CounterType Counter::getType() const { return type; }
CounterStatus Counter::getStatus() const { return status; }
int Counter::getOpenTime() const { return openTime; }
int Counter::getBusyUntil() const { return busyUntil; }
int Counter::getBreakEndTime() const { return breakEndTime; }
Customer* Counter::getCurrentCustomer() const { return currentCustomer; }
LinkedQueue<Customer*>& Counter::getQueue() { return queue; }

bool Counter::isAvailable() const
{
	// TODO
	return false;
}

int Counter::getLoad() const
{
	// TODO
	return 0;
}

void Counter::open()
{
	// TODO
}

void Counter::startService(Customer* c, int finishTime)
{
	// TODO
}

Customer* Counter::finishService()
{
	// TODO
	return nullptr;
}

bool Counter::needsBreak() const
{
	// TODO
	return false;
}

void Counter::startBreak(int currentTime)
{
	// TODO
}

void Counter::endBreak()
{
	// TODO
}
