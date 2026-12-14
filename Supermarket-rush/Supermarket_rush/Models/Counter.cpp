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
	return status == CounterStatus::FREE;
}

int Counter::getLoad() const
{
	int load = queue.getCount();
	if (status == CounterStatus::BUSY || status == CounterStatus::ON_BREAK)
		load++;
	return load;
}

void Counter::open()
{
	if (status == CounterStatus::NOT_OPEN)
		status = CounterStatus::FREE;
}

void Counter::startService(Customer* c, int finishTime)
{
	if (c == nullptr)
		return;

	currentCustomer = c;
	busyUntil = finishTime;
	status = CounterStatus::BUSY;
}

Customer* Counter::finishService()
{
	Customer* finished = currentCustomer;
	currentCustomer = nullptr;
	busyUntil = 0;

	if (finished != nullptr)
	{
		servedSinceBreak++;
		totalServed++;
	}

	if (status == CounterStatus::BUSY)
		status = CounterStatus::FREE;

	return finished;
}

bool Counter::needsBreak() const
{
	return breakAfter > 0 && breakDuration > 0 && servedSinceBreak >= breakAfter;
}

void Counter::startBreak(int currentTime)
{
	status = CounterStatus::ON_BREAK;
	breakEndTime = currentTime + breakDuration;
	servedSinceBreak = 0;
}

void Counter::endBreak()
{
	if (status == CounterStatus::ON_BREAK)
	{
		status = CounterStatus::FREE;
		breakEndTime = 0;
	}
}
