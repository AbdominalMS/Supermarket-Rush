#pragma once
#include <string>
using namespace std;
#include "Event.h"
#include "../Defs.h"

class Product;

// A TS PID NAME CATEGORY PRICE STOCK
class AddProductEvent : public Event
{
private:
	Product* product;   // allocated once by the loader; engine deletes it if the add is rejected
public:
	AddProductEvent(int timestamp, Product* product);
	void execute(Supermarket* pSM) override;
};

// D TS PID
class RemoveProductEvent : public Event
{
private:
	int productId;
public:
	RemoveProductEvent(int timestamp, int productId);
	void execute(Supermarket* pSM) override;
};

// M TS PID PRICE STOCK
class UpdateProductEvent : public Event
{
private:
	int productId, newPrice, newStock;
public:
	UpdateProductEvent(int timestamp, int productId, int newPrice, int newStock);
	void execute(Supermarket* pSM) override;
};

// R TS PID QTY
class RestockEvent : public Event
{
private:
	int productId, quantity;
public:
	RestockEvent(int timestamp, int productId, int quantity);
	void execute(Supermarket* pSM) override;
};

// F TS PID
class FindByIdEvent : public Event
{
private:
	int productId;
public:
	FindByIdEvent(int timestamp, int productId);
	void execute(Supermarket* pSM) override;
};

// G TS NAME
class FindByNameEvent : public Event
{
private:
	string name;
public:
	FindByNameEvent(int timestamp, const string& name);
	void execute(Supermarket* pSM) override;
};

// O TS KEY ORDER
class SortReportEvent : public Event
{
private:
	SortKey key;
	SortOrder order;
public:
	SortReportEvent(int timestamp, SortKey key, SortOrder order);
	void execute(Supermarket* pSM) override;
};
