#pragma once
#include "../Defs.h"

// A customer. Allocated ONCE (when its check-in event is loaded); lists only store Customer*.
class Customer
{
private:
	int id;
	CustomerType type;
	CustomerStatus status;
	bool escalated;          // true if moved from Regular to the Express queue
	bool autoEscalated;      // escalated by AutoE (counted in statistics)

	int checkInTime;         // CT
	int joinQueueTime;       // used for AutoE waiting check
	int waitingTime;         // WT
	int serviceTime;         // ST
	int finishTime;          // FT = CT + WT + ST

	CartLine* cart;          // array of K lines (owned by the customer)
	int cartSize;            // K
	int requestedItems;      // sum of requested quantities (used by the priority equation)
	int acceptedItems;       // sum of accepted quantities (ITEMS in the output)
	int billTotal;

	int counterId;           // counter that served this customer (-1 if none)

public:
	Customer(int id, CustomerType type, int checkInTime, CartLine* cart, int cartSize);
	~Customer();
	Customer(const Customer&) = delete;              // never copy a customer
	Customer& operator=(const Customer&) = delete;

	int getId() const;
	CustomerType getType() const;
	CustomerStatus getStatus() const;
	bool isEscalated() const;
	bool isAutoEscalated() const;
	int getCheckInTime() const;
	int getJoinQueueTime() const;
	int getWaitingTime() const;
	int getServiceTime() const;
	int getFinishTime() const;
	CartLine* getCart() const;
	int getCartSize() const;
	int getRequestedItems() const;
	int getAcceptedItems() const;
	int getBillTotal() const;
	int getCounterId() const;

	void setStatus(CustomerStatus s);
	void setJoinQueueTime(int t);
	void escalate(bool automatic);   // Regular -> Express queue
	void setServiceInfo(int counterId, int startTime, int serviceTime, int acceptedItems, int billTotal);
};
