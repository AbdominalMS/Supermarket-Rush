#pragma once
#include <string>
using namespace std;

// A product in the catalogue. Allocated ONCE; every list only stores Product*.
class Product
{
private:
	int id;
	string name;
	string category;
	int unitPrice;
	int stock;   // never negative

public:
	Product(int id, const string& name, const string& category, int unitPrice, int stock);

	int getId() const;
	const string& getName() const;
	const string& getCategory() const;
	int getUnitPrice() const;
	int getStock() const;

	void setUnitPrice(int price);
	bool setStock(int newStock);        // false if newStock < 0
	void addStock(int qty);             // restock / undo
	int takeStock(int requestedQty);    // returns accepted qty = min(requested, stock)
};
