#pragma once

class Supermarket;

// Base class of every input-file event. The engine calls execute() at the event's timestamp.
class Event
{
protected:
	int timestamp;

public:
	Event(int timestamp) : timestamp(timestamp) {}
	virtual ~Event() {}

	int getTimestamp() const { return timestamp; }
	virtual void execute(Supermarket* pSM) = 0;
};
