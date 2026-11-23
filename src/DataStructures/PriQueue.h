#pragma once

// Max-heap priority queue (array based, grows when full).
// Used for the store-wide Express queue: dequeue gives the highest priority.
template <typename T>
class PriQueue
{
private:
	struct HeapEntry
	{
		T item;
		int priority;
	};

	HeapEntry* heap;
	int count;
	int capacity;

	void reheapUp(int index);
	void reheapDown(int index);
	void grow();

public:
	PriQueue(int initialCapacity = 16)
		: heap(new HeapEntry[initialCapacity]), count(0), capacity(initialCapacity) {}
	~PriQueue() { delete[] heap; }
	PriQueue(const PriQueue<T>&) = delete;
	PriQueue<T>& operator=(const PriQueue<T>&) = delete;

	bool isEmpty() const;
	int getCount() const;
	bool enqueue(const T& item, int priority);
	bool dequeue(T& item, int& priority);
	bool peek(T& item, int& priority) const;
	bool remove(const T& item);   // for a Leave event on a waiting Express customer
};

// TODO: implement PriQueue<T> member functions here.
