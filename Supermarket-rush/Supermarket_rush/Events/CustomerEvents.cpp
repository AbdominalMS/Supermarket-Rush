#include "CustomerEvents.h"
#include "../Supermarket/Supermarket.h"

CheckInEvent::CheckInEvent(int timestamp, Customer* customer)
	: Event(timestamp), customer(customer)
{
}

void CheckInEvent::execute(Supermarket* pSM)
{
	// TODO: pSM->checkIn(customer);
}

LeaveEvent::LeaveEvent(int timestamp, int customerId)
	: Event(timestamp), customerId(customerId)
{
}

void LeaveEvent::execute(Supermarket* pSM)
{
	// TODO: pSM->customerLeave(customerId);
}

UrgentEvent::UrgentEvent(int timestamp, int customerId)
	: Event(timestamp), customerId(customerId)
{
}

void UrgentEvent::execute(Supermarket* pSM)
{
	// TODO: pSM->escalateCustomer(customerId, false);
}
