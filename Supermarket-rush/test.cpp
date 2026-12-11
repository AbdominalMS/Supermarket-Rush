#include <iostream>
#include "Supermarket_rush/Models/Product.h"

using namespace std;

int main() {
	Product milk(101, "Milk", "Dairy", 25, 40);

	cout << "Initial stock: " << milk.getStock() << endl;

	int accepted = milk.takeStock(45);

	cout << "Accepted: " << accepted << endl;
	cout << "Remaining: " << milk.getStock() << endl;

	milk.setUnitPrice(30);
	cout << "New Price: " << milk.getUnitPrice() << endl;

	bool result = milk.setStock(-5);

	cout << "Invalid update accepted? " << result << endl;
}