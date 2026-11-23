#pragma once
#include "Node.h"

// Linked Stack
template <typename T>
class LinkedStack
{
private:
	Node<T>* topPtr;
	int count;

public:
	LinkedStack() : topPtr(nullptr), count(0) {}
	~LinkedStack();
	LinkedStack(const LinkedStack<T>&) = delete;
	LinkedStack<T>& operator=(const LinkedStack<T>&) = delete;

	bool isEmpty() const;
	int getCount() const;
	bool push(const T& item);
	bool pop(T& item);	
	bool peek(T& item) const;
};

template <typename T>
LinkedStack<T>::~LinkedStack()
{
	T temp;
	while (pop(temp));
}

template <typename T>
bool LinkedStack<T>::isEmpty() const
{
	return topPtr == nullptr;
}

template <typename T>
int LinkedStack<T>::getCount() const
{
	return count;
}

template <typename T>
bool LinkedStack<T>::push(const T& item) {
	Node<T>* newNodePtr = new Node<T>(item, topPtr);
	topPtr = newNodePtr;
	count++;
	return true;
}

template <typename T>
bool LinkedStack<T>::pop(T& item) {
	if (isEmpty()) return false;

	Node<T>* NodetoDeletePtr = topPtr;
	item = topPtr->getItem();
	topPtr = topPtr->getNext();

	delete NodetoDeletePtr;
	count--;
	return true;
}

template <typename T>
bool LinkedStack<T>::peek(T& item) const {
	if (isEmpty()) return false;

	item = topPtr->getItem();
	return true;
}

