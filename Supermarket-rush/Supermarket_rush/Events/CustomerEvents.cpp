#include "CustomerEvents.h"
#include "../Supermarket/Supermarket.h"

CheckInEvent::CheckInEvent(int timestamp, Customer* customer)
	: Event(timestamp), customer(customer)
{
}

// C event: the customer arrives. The supermarket puts it in a queue.
void CheckInEvent::execute(Supermarket* pSM)
{
	pSM->checkIn(customer);
}

LeaveEvent::LeaveEvent(int timestamp, int customerId)
	: Event(timestamp), customerId(customerId)
{
}

// L event: the customer leaves before being served.
void LeaveEvent::execute(Supermarket* pSM)
{
	pSM->customerLeave(customerId);
}

UrgentEvent::UrgentEvent(int timestamp, int customerId)
	: Event(timestamp), customerId(customerId)
{
}

// U event: manual escalation to the Express queue (false = not automatic).
void UrgentEvent::execute(Supermarket* pSM)
{
	pSM->escalateCustomer(customerId, false);
}
