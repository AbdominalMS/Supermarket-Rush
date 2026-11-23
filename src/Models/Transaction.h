#pragma once

class Customer;

// A finished purchase. The accepted lines are NOT copied: they are read from
// the customer's cart (acceptedQty / unitPrice), so the transaction only points to it.
class Transaction
{
private:
	int number;        // 1, 2, 3 ... in creation order
	Customer* customer;
	int counterId;
	int finishTime;
	int billTotal;

public:
	Transaction(int number, Customer* customer, int counterId, int finishTime, int billTotal);

	int getNumber() const;
	Customer* getCustomer() const;
	int getCounterId() const;
	int getFinishTime() const;
	int getBillTotal() const;
};
