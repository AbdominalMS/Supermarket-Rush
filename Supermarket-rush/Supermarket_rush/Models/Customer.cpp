#include "Customer.h"

Customer::Customer(int id, CustomerType type, int checkInTime, CartLine* cart, int cartSize)
	: id(id), type(type), status(CustomerStatus::WAITING), escalated(false), autoEscalated(false),
	  checkInTime(checkInTime), joinQueueTime(checkInTime), waitingTime(0), serviceTime(0), finishTime(0),
	  cart(cart), cartSize(cartSize), requestedItems(0), acceptedItems(0), billTotal(0), counterId(-1)
{
	// TODO: compute requestedItems from the cart
}

Customer::~Customer()
{
	// TODO: free the cart array
}

int Customer::getId() const { return id; }
CustomerType Customer::getType() const { return type; }
CustomerStatus Customer::getStatus() const { return status; }
bool Customer::isEscalated() const { return escalated; }
bool Customer::isAutoEscalated() const { return autoEscalated; }
int Customer::getCheckInTime() const { return checkInTime; }
int Customer::getJoinQueueTime() const { return joinQueueTime; }
int Customer::getWaitingTime() const { return waitingTime; }
int Customer::getServiceTime() const { return serviceTime; }
int Customer::getFinishTime() const { return finishTime; }
CartLine* Customer::getCart() const { return cart; }
int Customer::getCartSize() const { return cartSize; }
int Customer::getRequestedItems() const { return requestedItems; }
int Customer::getAcceptedItems() const { return acceptedItems; }
int Customer::getBillTotal() const { return billTotal; }
int Customer::getCounterId() const { return counterId; }

void Customer::setStatus(CustomerStatus s) { status = s; }
void Customer::setJoinQueueTime(int t) { joinQueueTime = t; }

void Customer::escalate(bool automatic)
{
	// TODO
}

void Customer::setServiceInfo(int counterId, int startTime, int serviceTime, int acceptedItems, int billTotal)
{
	// TODO: set WT, ST, FT, ITEMS, TOTAL, counterId
}
