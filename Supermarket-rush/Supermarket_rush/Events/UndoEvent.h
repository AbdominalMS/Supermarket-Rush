#pragma once
#include "Event.h"

// Z TS
class UndoEvent : public Event
{
public:
	UndoEvent(int timestamp);
	void execute(Supermarket* pSM) override;
};
