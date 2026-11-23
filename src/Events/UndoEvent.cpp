#include "UndoEvent.h"
#include "../Supermarket/Supermarket.h"

UndoEvent::UndoEvent(int timestamp) : Event(timestamp) {}

void UndoEvent::execute(Supermarket* pSM)
{
	// TODO: pSM->undoLastTransaction();
}
