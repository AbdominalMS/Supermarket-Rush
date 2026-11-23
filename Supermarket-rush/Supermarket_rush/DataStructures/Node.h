#pragma once

// Singly linked node used by LinkedQueue and LinkedStack.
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

// TODO: implement Node<T> member functions here (templates must stay in the header).
