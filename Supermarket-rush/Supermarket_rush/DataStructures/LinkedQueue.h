#pragma once
#include "Node.h"

// FIFO queue (linked). Used for: each counter's Regular queue, the events list,
// done customers, and the output log lines.
// remove() supports Leave / escalation from the middle of a counter queue.
template <typename T>
class LinkedQueue
{
private:
	Node<T>* frontPtr;
	Node<T>* backPtr;
	int count;

public:
	LinkedQueue() : frontPtr(nullptr), backPtr(nullptr), count(0) {}
	~LinkedQueue() { /* TODO: delete all nodes (not the items they point to) */ }
	LinkedQueue(const LinkedQueue<T>&) = delete;            // share, don't copy
	LinkedQueue<T>& operator=(const LinkedQueue<T>&) = delete;

	bool isEmpty() const;
	int getCount() const;
	bool enqueue(const T& item);
	bool dequeue(T& item);
	bool peek(T& item) const;
	bool remove(const T& item);   // removes the first node equal to item
};

// TODO: implement LinkedQueue<T> member functions here.
