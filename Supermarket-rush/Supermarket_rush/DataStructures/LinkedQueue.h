#pragma once
#include "Node.h"

// For Regular Customers
template <typename T>
class LinkedQueue
{
private:
	Node<T>* frontPtr;
	Node<T>* backPtr;
	int count;

public:
	LinkedQueue() : frontPtr(nullptr), backPtr(nullptr), count(0) {}
	~LinkedQueue(); 
	LinkedQueue(const LinkedQueue<T>&) = delete;
	LinkedQueue<T>& operator=(const LinkedQueue<T>&) = delete;

	bool isEmpty() const;
	int getCount() const;
	bool enqueue(const T& item);
	bool dequeue(T& item);
	bool peek(T& item) const;
	bool remove(const T& item);
	void toArray(T* arr) const;   // copies items front -> back (arr must hold getCount() items)
};

template <typename T>
LinkedQueue<T>::~LinkedQueue()
{
	T temp;
	while (dequeue(temp));
}

template <typename T>
bool LinkedQueue<T>::isEmpty() const {
	return frontPtr == nullptr;
}

template <typename T>
int LinkedQueue<T>::getCount() const
{
	return count;
}

template <typename T>
bool LinkedQueue<T>::enqueue(const T& item) {
	Node<T>* newNodeptr = new Node<T>(item);

	if (isEmpty()) {
		frontPtr = newNodeptr;
	}
	else {
		backPtr->setNext(newNodeptr);
	}

	backPtr = newNodeptr;
	count++;
	return true;
}

template <typename T>
bool LinkedQueue<T>::dequeue(T& item) {
	if (isEmpty()) {
		return false;
	}

	Node<T>* nodeToDeletePtr = frontPtr;
	item = frontPtr->getItem();
	frontPtr = frontPtr->getNext();

	if (frontPtr == nullptr) {
		backPtr = nullptr;
	}

	delete nodeToDeletePtr;
	count--;
	return true;
}

template <typename T>
bool LinkedQueue<T>::peek(T& item) const {
	if (isEmpty()) return false;

	item = frontPtr->getItem();
	return true;
}

template <typename T>
bool LinkedQueue<T>::remove(const T& item) {
	if (isEmpty()) return false;

	Node<T>* curr = frontPtr;
	Node<T>* prev = nullptr;

	while (curr != nullptr) {
		if (curr->getItem() == item) {
			if (prev == nullptr) {
				frontPtr = curr->getNext();
				if (frontPtr == nullptr) {
					backPtr = nullptr; 
				}
			}
			else { 
				prev->setNext(curr->getNext());
				if (curr == backPtr) {
					backPtr = prev;
				}
			}

			delete curr;
			count--;
			return true; 
		}

		prev = curr;
		curr = curr->getNext();
	}

	return false;
}

// Used by the display (console / GUI): read the queue without changing it.
template <typename T>
void LinkedQueue<T>::toArray(T* arr) const
{
	int i = 0;
	Node<T>* curr = frontPtr;
	while (curr != nullptr)
	{
		arr[i] = curr->getItem();
		i++;
		curr = curr->getNext();
	}
}
