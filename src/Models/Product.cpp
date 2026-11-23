#include "Product.h"

Product::Product(int id, const std::string& name, const std::string& category, int unitPrice, int stock)
	: id(id), name(name), category(category), unitPrice(unitPrice), stock(stock)
{
}

int Product::getId() const { return id; }
const std::string& Product::getName() const { return name; }
const std::string& Product::getCategory() const { return category; }
int Product::getUnitPrice() const { return unitPrice; }
int Product::getStock() const { return stock; }

void Product::setUnitPrice(int price)
{
	// TODO
}

bool Product::setStock(int newStock)
{
	// TODO
	return false;
}

void Product::addStock(int qty)
{
	// TODO
}

int Product::takeStock(int requestedQty)
{
	// TODO
	return 0;
}
