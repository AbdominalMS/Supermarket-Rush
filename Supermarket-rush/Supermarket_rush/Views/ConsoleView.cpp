#include <iostream>
#include <string>
#include "ConsoleView.h"
#include "../Supermarket/Supermarket.h"
#include "../Models/Counter.h"
#include "../Models/Customer.h"
#include "../Models/Product.h"
using namespace std;

namespace
{
	// "Counter 2 (Standard)" padded to the same width for every counter
	string counterName(Counter* ctr)
	{
		string name = "Counter " + to_string(ctr->getId());
		if (ctr->getType() == CounterType::EXPRESS)
			name += " (Express): ";
		else
			name += " (Standard):";
		return name;
	}

	string counterStatusText(Counter* ctr)
	{
		switch (ctr->getStatus())
		{
		case CounterStatus::BUSY:
			return "busy with customer " + to_string(ctr->getCurrentCustomer()->getId())
				+ " until t=" + to_string(ctr->getBusyUntil());
		case CounterStatus::ON_BREAK:
			return "on break until t=" + to_string(ctr->getBreakEndTime());
		case CounterStatus::NOT_OPEN:
			return "not open yet (opens at t=" + to_string(ctr->getOpenTime()) + ")";
		default:
			return "free";
		}
	}

	// Prints "[4] [5] [9]" for a list of customers, or "(empty)".
	void printCustomers(Customer** arr, int n)
	{
		if (n == 0)
		{
			cout << "(empty)";
			return;
		}
		for (int i = 0; i < n; i++)
		{
			cout << "[" << arr[i]->getId();
			if (arr[i]->isEscalated())
				cout << "*";   // * = a Regular customer that was escalated to Express
			cout << "] ";
		}
	}

	void printQueue(const LinkedQueue<Customer*>& q)
	{
		int n = q.getCount();
		Customer** arr = new Customer*[n > 0 ? n : 1];
		q.toArray(arr);
		printCustomers(arr, n);
		delete[] arr;
	}
}

void ConsoleView::printSnapshot(Supermarket& sm)
{
	cout << "\n======== Timestep " << sm.getLastStepTime() << " ========\n";

	// 1) every counter with its status and its queue
	for (int i = 0; i < sm.getCounterCount(); i++)
	{
		Counter* ctr = sm.getCounter(i);
		string status = counterStatusText(ctr);
		cout << counterName(ctr) << " " << status;
		for (int pad = (int)status.length(); pad < 40; pad++)
			cout << " ";
		cout << "  Queue: ";
		printQueue(ctr->getQueue());
		cout << "\n";
	}

	// 2) Regular customers waiting because no counter is open yet (only shown if any)
	if (!sm.getWaitingForCounter().isEmpty())
	{
		cout << "Waiting for a counter to open: ";
		printQueue(sm.getWaitingForCounter());
		cout << "\n";
	}

	// 3) Express queue in priority (service) order
	const PriQueue<Customer*>& express = sm.getExpressQueue();
	int expressCount = express.getCount();
	Customer** expressArr = new Customer*[expressCount > 0 ? expressCount : 1];
	express.toArray(expressArr);
	cout << "Waiting Express: ";
	printCustomers(expressArr, expressCount);
	cout << "\n";
	delete[] expressArr;

	// 4) customers being served right now
	cout << "In-Service: ";
	int inService = 0;
	for (int i = 0; i < sm.getCounterCount(); i++)
	{
		Counter* ctr = sm.getCounter(i);
		if (ctr->getStatus() == CounterStatus::BUSY)
		{
			cout << "[" << ctr->getCurrentCustomer()->getId() << " -> C" << ctr->getId() << "] ";
			inService++;
		}
	}
	if (inService == 0)
		cout << "(none)";
	cout << "\n";

	// 5) done count and history size
	const Statistics& st = sm.getStatistics();
	cout << "Done so far: " << st.served
		<< "   Transactions in history: " << sm.getHistory().getCount()
		<< "   Revenue: " << st.revenue << "\n";

	// 6) products with low or zero stock
	BSTree<Product*>& catalogue = sm.getCatalogue();
	int productCount = catalogue.getCount();
	Product** products = new Product*[productCount > 0 ? productCount : 1];
	catalogue.toArray(products);
	cout << "Low stock: ";
	int lowCount = 0;
	for (int i = 0; i < productCount; i++)
	{
		if (products[i]->getStock() <= LOW_STOCK_LIMIT)
		{
			if (lowCount > 0)
				cout << ", ";
			cout << products[i]->getId() << " " << products[i]->getName() << " (" << products[i]->getStock() << ")";
			lowCount++;
		}
	}
	if (lowCount == 0)
		cout << "(none)";
	cout << "\n";
	delete[] products;
}

void ConsoleView::run(Supermarket& sm)
{
	bool waitForEnter = true;
	while (!sm.isFinished())
	{
		sm.step();
		printSnapshot(sm);

		if (waitForEnter)
		{
			cout << "-- press Enter to continue (q + Enter = run to the end) --";
			string line;
			if (!getline(cin, line) || line == "q" || line == "Q")
				waitForEnter = false;   // no more pauses, but snapshots are still printed
		}
	}
	cout << "\n======== Simulation finished ========\n";
}
