#include <iostream>
#include<sstream>
#include<climits>
#include<string>
#include "Supermarket.h"
#include "FileIO.h"
#include "../Models/Product.h"
#include "../Models/Customer.h"
#include "../Models/Counter.h"
#include "../Models/Transaction.h"
#include "../Events/Event.h"
#include "../DataStructures/Sorting.h"

Supermarket::Supermarket()
{


}

Supermarket::~Supermarket()
{
	// TODO: delete every Counter, Product, Customer, Transaction and Event exactly once
}

// ================= entry points =================

bool Supermarket::loadInput(const string& fileName)
{
	return FileIO::loadInput(fileName, *this);
}

void Supermarket::simulate()
{
	// TODO: loop over time steps until isFinished():
	//   finishServices(); endBreaksAndOpenCounters(); executeEvents(); autoEscalate(); assignCounters(); currentTime++;
}

bool Supermarket::writeOutput(const string& fileName)
{
	return FileIO::writeOutput(fileName, *this);
}

// ================= setup =================

void Supermarket::setUtilities(int pay, int bag, int pe, int ps, int autoE)
{
	payDuration = pay;
	bagDuration = bag;
	expressPerItem = pe;
	standardPerItem = ps;
	autoEscalationLimit = autoE;
}

void Supermarket::setCounters(Counter** counterArray, int count)
{
	counters = counterArray;
	counterCount = count;
}

bool Supermarket::addInitialProduct(Product* p)
{
	
	if (p == nullptr)
		return false;

	if (p->getUnitPrice() <= 0 || p->getStock() < 0)
		return false;
	return catalogue.insert(p->getId(), p);
}

void Supermarket::addEvent(Event* e)
{
	// TODO
}

// ================= time step =================

void Supermarket::finishServices()
{
	// TODO
}

void Supermarket::endBreaksAndOpenCounters()
{
	// TODO
}

void Supermarket::executeEvents()
{
	// TODO
}

void Supermarket::autoEscalate()
{
	// TODO
}

void Supermarket::assignCounters()
{
	// TODO
}

// ================= helpers =================

bool Supermarket::isFinished() const
{
	// TODO
	return true;
}

Counter* Supermarket::chooseQueueFor(Customer* c) const
{
	// TODO
	return nullptr;
}

bool Supermarket::startService(Customer* c, Counter* counter)
{
	// TODO
	return false;
}

int Supermarket::computePriority(Customer* c) const
{
	// TODO
	return 0;
}

void Supermarket::log(const string& line)
{
	// TODO
}

// ================= customer operations =================

void Supermarket::checkIn(Customer* c)
{
	// TODO
}

void Supermarket::customerLeave(int customerId)
{
	// TODO
}

void Supermarket::escalateCustomer(int customerId, bool automatic)
{
	// TODO
}

// ================= product operations =================

void Supermarket::addProduct(Product* p)
{
	if (p == nullptr) return;

	if (p->getUnitPrice() <= 0 || p->getStock() < 0) {
		log("ADD" + to_string(p->getId()) + "-> Rejected: Invalid Product Data");

		delete p;
		return;
	}

	if (!catalogue.insert(p->getId(), p)) {
		log("ADD " + to_string(p->getId()) + "-> Rejected: Duplicate ID");
		delete p;
		return;
	}

	log("ADD " + to_string(p->getId()) + " " + p->getName() + " -> Done");
}

void Supermarket::removeProduct(int productId)
{
	Product* p = nullptr;

	if (!catalogue.remove(productId, p)) {
		log("REMOVE " + to_string(productId) + "-> REJECTED: PRODUCT NOT FOUND");

		return;
	}

	log("REMOVE " + to_string(productId) + "-> OK");

	delete p;
}

void Supermarket::updateProduct(int productId, int newPrice, int newStock)
{
	Product* p = nullptr;

	if (!catalogue.find(productId, p))
	{
		log("UPDATE " + to_string(productId) + " -> REJECTED: PRODUCT NOT FOUND");

		return;
	}

	if (newPrice <= 0 || newStock < 0) {
		log("UPDATE " + to_string(productId) + " -> REJECTED: INVALID PRICE OR STOCK");

		return;
	}
	p->setUnitPrice(newPrice);
	p->setStock(newStock);

	log("UPDATE: " + to_string(productId) + " PRICE = " + to_string(newPrice) + " STOCK = " + to_string(newStock) + " -> OK");
}

void Supermarket::restockProduct(int productId, int quantity)
{
	Product* p = nullptr;

	if (!catalogue.find(productId, p))
	{
		log("RESTOCK: " + to_string(productId) + " -> REJECTED: PRODUCT NOT FOUND");

		return;
	}

	if (quantity <= 0 || p->getStock() > INT_MAX - quantity) {
		log("RESTOCK: " + to_string(productId) + "-> REJECTED: invalid Quantity");

		return;
	}
	p->addStock(quantity);

	log("RESTOCK: " + to_string(productId) + " + " + to_string(quantity) + " -> OK");
}

void Supermarket::findProductById(int productId)
{
	Product* p = nullptr;

	if (!catalogue.find(productId, p)) {
		log("Find ID " + to_string(productId) + " -> Not Found");

		return;
	}

	ostringstream message;

	message << "Find ID " << productId << " -> " << p->getName() << " " << p->getCategory() << "  " << "price = " << p->getUnitPrice() << " " << "Stock = " << p->getStock();
	log(message.str());
}
// No function to get Name in Hash Tables
// pros should iterate through all products
void Supermarket::findProductByName(const string& name)
{
	int n = catalogue.getCount();

	Product** Products = (n > 0) ? new Product * [n] : nullptr;

	catalogue.toArray(Products);

	ostringstream result;

	int matches = 0;

	
	for (int i = 0; i < n; i++) {
		if (Products[i]->getName() == name) {
			Product* p = Products[i];

			result << p->getId() << " " << p->getName() << " " << p->getCategory() << " " << p->getUnitPrice() << " " << p->getStock() << " \n";

			matches++;
		}
	}

	if (matches == 0) {
		log("FIND NAME " + name + " -> NOT FOUND");
	}
	else {
		ostringstream message;

		message << "FIND NAME " << name << " ->" << matches << "match(es)\n" << result.str();
		log(message.str());
	}

	delete[] Products;
}


void Supermarket::sortReport(SortKey key, SortOrder order)
{
	// TODO
}

// ================= transactions =================

void Supermarket::undoLastTransaction()
{
	// TODO
}

// ================= getters =================

int Supermarket::getCounterCount() const { return counterCount; }
Counter* Supermarket::getCounter(int index) const { return counters[index]; }
LinkedQueue<Customer*>& Supermarket::getDoneCustomers() { return doneCustomers; }
LinkedQueue<string>& Supermarket::getOperationsLog() { return operationsLog; }
LinkedQueue<string>& Supermarket::getSortReports() { return sortReports; }
HashTable<Product*>& Supermarket::getCatalogue() { return catalogue; }
const Statistics& Supermarket::getStatistics() const { return stats; }
