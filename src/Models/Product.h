#pragma once
#include <string>

// A product in the catalogue. Allocated ONCE; every list only stores Product*.
class Product
{
private:
	int id;
	std::string name;
	std::string category;
	int unitPrice;
	int stock;   // never negative

public:
	Product(int id, const std::string& name, const std::string& category, int unitPrice, int stock);

	int getId() const;
	const std::string& getName() const;
	const std::string& getCategory() const;
	int getUnitPrice() const;
	int getStock() const;

	void setUnitPrice(int price);
	bool setStock(int newStock);        // false if newStock < 0
	void addStock(int qty);             // restock / undo
	int takeStock(int requestedQty);    // returns accepted qty = min(requested, stock)
};
