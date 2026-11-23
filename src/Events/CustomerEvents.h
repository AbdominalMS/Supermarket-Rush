#pragma once
#include "Event.h"

class Customer;

// C TYP TS ID K P1 Q1 ... PK QK
class CheckInEvent : public Event
{
private:
	Customer* customer;   // allocated once by the loader, handed to the engine on execute
public:
	CheckInEvent(int timestamp, Customer* customer);
	void execute(Supermarket* pSM) override;
};

// L TS ID
class LeaveEvent : public Event
{
private:
	int customerId;
public:
	LeaveEvent(int timestamp, int customerId);
	void execute(Supermarket* pSM) override;
};

// U TS ID
class UrgentEvent : public Event
{
private:
	int customerId;
public:
	UrgentEvent(int timestamp, int customerId);
	void execute(Supermarket* pSM) override;
};
