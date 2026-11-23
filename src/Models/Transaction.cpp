#include "Transaction.h"

Transaction::Transaction(int number, Customer* customer, int counterId, int finishTime, int billTotal)
	: number(number), customer(customer), counterId(counterId), finishTime(finishTime), billTotal(billTotal)
{
}

int Transaction::getNumber() const { return number; }
Customer* Transaction::getCustomer() const { return customer; }
int Transaction::getCounterId() const { return counterId; }
int Transaction::getFinishTime() const { return finishTime; }
int Transaction::getBillTotal() const { return billTotal; }
