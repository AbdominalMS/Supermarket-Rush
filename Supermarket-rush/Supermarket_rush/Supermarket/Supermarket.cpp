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
	// TODO
	return false;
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
	// TODO
}

void Supermarket::removeProduct(int productId)
{
	// TODO
}

void Supermarket::updateProduct(int productId, int newPrice, int newStock)
{
	// TODO
}

void Supermarket::restockProduct(int productId, int quantity)
{
	// TODO
}

void Supermarket::findProductById(int productId)
{
	// TODO
}

void Supermarket::findProductByName(const string& name)
{
	// TODO
}

void Supermarket::sortReport(SortKey key, SortOrder order)
{
	// TODO
}

// ================= transactions =================

void Supermarket::undoLastTransaction()
{
	if (history.isEmpty())
	{
		log("t=" + to_string(currentTime) + " UNDO ignored: no transactions in history");
		return;
	}

	Transaction* tx = nullptr;
	history.pop(tx);
	if (tx == nullptr)
		return;

	Customer* customer = tx->getCustomer();
	if (customer != nullptr)
	{
		CartLine* cart = customer->getCart();
		int cartSize = customer->getCartSize();

		if (cart != nullptr)
		{
			for (int i = 0; i < cartSize; i++)
			{
				if (cart[i].acceptedQty > 0)
				{
					Product* product = nullptr;
					if (catalogue.find(cart[i].productId, product) && product != nullptr)
					{
						product->addStock(cart[i].acceptedQty);
					}
				}
			}
		}

		customer->setStatus(CustomerStatus::UNDONE);
	}

	stats.transactionsUndone++;
	stats.revenue -= tx->getBillTotal();

	int customerId = (customer != nullptr) ? customer->getId() : -1;
	log("t=" + to_string(currentTime) + " UNDO Transaction #" + to_string(tx->getNumber())
		+ " Customer " + to_string(customerId) + " Refund " + to_string(tx->getBillTotal()));

	delete tx;
}

// ================= getters =================

int Supermarket::getCounterCount() const { return counterCount; }
Counter* Supermarket::getCounter(int index) const { return counters[index]; }
LinkedQueue<Customer*>& Supermarket::getDoneCustomers() { return doneCustomers; }
LinkedQueue<string>& Supermarket::getOperationsLog() { return operationsLog; }
LinkedQueue<string>& Supermarket::getSortReports() { return sortReports; }
HashTable<Product*>& Supermarket::getCatalogue() { return catalogue; }
const Statistics& Supermarket::getStatistics() const { return stats; }
