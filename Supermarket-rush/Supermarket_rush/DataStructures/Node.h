#pragma once

// Used by LinkedQueue and LinkedStack.
template <typename T>
class Node
{
private:
	T item;
	Node<T>* next;

public:
	Node();
	Node(const T& item, Node<T>* next = nullptr);

	void setItem(const T& item);
	void setNext(Node<T>* next);
	T getItem() const;
	Node<T>* getNext() const;
};


template <typename T>
Node<T>::Node() : item(), next(nullptr) {}

template <typename T>
Node<T>::Node(const T& item, Node<T>* next) : item(item), next(next) {}

template <typename T>
void Node<T>::setItem(const T& item)
{
	this->item = item;
}

template <typename T>
void Node<T>::setNext(Node<T>* next)
{
	this->next = next;
}

template <typename T>
T Node<T>::getItem() const
{
	return item;
}

template <typename T>
Node<T>* Node<T>::getNext() const
{
	return next;
}
