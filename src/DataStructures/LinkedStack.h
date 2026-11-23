#pragma once
#include "Node.h"

// LIFO stack (linked). Used for the transaction history: Undo pops the latest one.
template <typename T>
class LinkedStack
{
private:
	Node<T>* topPtr;
	int count;

public:
	LinkedStack() : topPtr(nullptr), count(0) {}
	~LinkedStack() { /* TODO: delete all nodes */ }
	LinkedStack(const LinkedStack<T>&) = delete;
	LinkedStack<T>& operator=(const LinkedStack<T>&) = delete;

	bool isEmpty() const;
	int getCount() const;
	bool push(const T& item);
	bool pop(T& item);
	bool peek(T& item) const;
};

// TODO: implement LinkedStack<T> member functions here.
