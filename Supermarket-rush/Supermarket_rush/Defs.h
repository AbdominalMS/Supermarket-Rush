#pragma once

// Shared enums and small structs used across the project.

enum class CustomerType { REGULAR, EXPRESS };

enum class CustomerStatus { WAITING, IN_SERVICE, DONE, LEFT, UNSERVED, UNDONE };

enum class CounterType { EXPRESS, STANDARD };

enum class CounterStatus { NOT_OPEN, FREE, BUSY, ON_BREAK };

enum class SortKey { PRICE, STOCK };

enum class SortOrder { ASCENDING, DESCENDING };

// One line of a customer's cart. Filled at check-in (productId, requestedQty)
// and completed when service starts (acceptedQty, unitPrice).
struct CartLine
{
	int productId = 0;
	int requestedQty = 0;
	int acceptedQty = 0;
	int unitPrice = 0;   // price at the moment service started
};

// Everything the "Statistics" part of the output file needs.
struct Statistics
{
	int totalCustomers = 0, expressCustomers = 0, regularCustomers = 0;
	int served = 0, unserved = 0, left = 0;
	int autoEscalated = 0;
	long long totalWaitTime = 0, totalServiceTime = 0;
	int transactionsCreated = 0, transactionsUndone = 0;
	long long revenue = 0;
	long long rejectedUnits = 0;
};

// A product with stock at or below this value is shown as "low stock" by the displays.
const int LOW_STOCK_LIMIT = 5;
