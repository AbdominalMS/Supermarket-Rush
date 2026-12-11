#include "Product.h"
#include <climits>

Product::Product(int id, const string& name, const string& category, int unitPrice, int stock)
	: id(id), name(name), category(category), unitPrice(unitPrice), stock(stock)
{
}

int Product::getId() const { return id; }
const string& Product::getName() const { return name; }
const string& Product::getCategory() const { return category; }
int Product::getUnitPrice() const { return unitPrice; }
int Product::getStock() const { return stock; }

void Product::setUnitPrice(int price)
{
	if (price > 0) 
	{
		unitPrice = price;
	}
}

bool Product::setStock(int newStock)
{
	if (newStock < 0) {
		return false;
	}
	stock = newStock;
	return true;
}

void Product::addStock(int qty)
{
	if (qty <= 0) {
		return;
	}

	if (stock > INT_MAX - qty) {
		return;
	}

	stock += qty;
}

int Product::takeStock(int requestedQty)
{
	if (requestedQty <= 0) {
		return 0;
	}

	int acceptedQty;

	if (requestedQty <= stock) {
		acceptedQty = requestedQty;
	}
	else {
		acceptedQty = stock;
	}

	stock -= acceptedQty;

	return acceptedQty;


	
}
