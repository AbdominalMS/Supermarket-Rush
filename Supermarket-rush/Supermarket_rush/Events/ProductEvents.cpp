#include "ProductEvents.h"
#include "../Supermarket/Supermarket.h"

AddProductEvent::AddProductEvent(int timestamp, Product* product)
	: Event(timestamp), product(product) {
	


}

void AddProductEvent::execute(Supermarket* pSM)
{
	// TODO: pSM->addProduct(product);
}

RemoveProductEvent::RemoveProductEvent(int timestamp, int productId)
	: Event(timestamp), productId(productId) {}

void RemoveProductEvent::execute(Supermarket* pSM)
{
	// TODO: pSM->removeProduct(productId);
}

UpdateProductEvent::UpdateProductEvent(int timestamp, int productId, int newPrice, int newStock)
	: Event(timestamp), productId(productId), newPrice(newPrice), newStock(newStock) {}

void UpdateProductEvent::execute(Supermarket* pSM)
{
	// TODO: pSM->updateProduct(productId, newPrice, newStock);
}

RestockEvent::RestockEvent(int timestamp, int productId, int quantity)
	: Event(timestamp), productId(productId), quantity(quantity) {}

void RestockEvent::execute(Supermarket* pSM)
{
	// TODO: pSM->restockProduct(productId, quantity);
}

FindByIdEvent::FindByIdEvent(int timestamp, int productId)
	: Event(timestamp), productId(productId) {}

void FindByIdEvent::execute(Supermarket* pSM)
{
	// TODO: pSM->findProductById(productId);
}

FindByNameEvent::FindByNameEvent(int timestamp, const string& name)
	: Event(timestamp), name(name) {}

void FindByNameEvent::execute(Supermarket* pSM)
{
	// TODO: pSM->findProductByName(name);
}

SortReportEvent::SortReportEvent(int timestamp, SortKey key, SortOrder order)
	: Event(timestamp), key(key), order(order) {}

void SortReportEvent::execute(Supermarket* pSM)
{
	// TODO: pSM->sortReport(key, order);
}
