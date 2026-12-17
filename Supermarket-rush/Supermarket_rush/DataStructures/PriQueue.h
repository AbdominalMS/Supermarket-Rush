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
	void toArray(T* arr) const;   // copies items in service order (highest priority first)
};

// ---------- PriQueue<T> member functions ----------
template <typename T>
bool PriQueue<T>::isEmpty() const {
	return count == 0;
}
template <typename T>
int PriQueue<T>::getCount() const {
	return count;
}
template <typename T>
bool PriQueue<T>::peek(T& item, int& priority) const {
	if (isEmpty()) return false;

	item = heap[0].item;
	priority = heap[0].priority;
	return true;
}
template <typename T>
void PriQueue<T>::grow() {
	int newCapacity = capacity * 2;
	HeapEntry* newHeap = new HeapEntry[newCapacity];

	for (int i = 0; i < count; i++) {
		newHeap[i] = heap[i];
	}

	delete[] heap;
	heap = newHeap;
	capacity = newCapacity;
}
template <typename T>
void PriQueue<T>::reheapUp(int index) {
	while (index > 0) {
		int parent = (index - 1) / 2;

		if (heap[index].priority > heap[parent].priority) {
			HeapEntry temp = heap[index];
			heap[index] = heap[parent];
			heap[parent] = temp;

			index = parent; 
		}
		else {
			break; 
		}
	}
}

template <typename T>
bool PriQueue<T>::enqueue(const T& item, int priority) {
	if (count == capacity) {
		grow();
	}

	heap[count].item = item;
	heap[count].priority = priority;
	reheapUp(count);
	count++;
	return true;
}
template <typename T>
void PriQueue<T>::reheapDown(int index) {
	while (true) {
		int left = 2 * index + 1;
		int right = 2 * index + 2;
		int largest = index; 
		if (left < count && heap[left].priority > heap[largest].priority) {
			largest = left;
		}
		if (right < count && heap[right].priority > heap[largest].priority) {
			largest = right;
		}
		if (largest != index) {
			HeapEntry temp = heap[index];
			heap[index] = heap[largest];
			heap[largest] = temp;

			index = largest; 
		}
		else {
			break; 
		}
	}
}
template <typename T>
bool PriQueue<T>::dequeue(T& item, int& priority) {
	if (isEmpty()) return false;

	item = heap[0].item;
	priority = heap[0].priority;

	count--;
	heap[0] = heap[count]; 
	if (count > 0) {
		reheapDown(0); 
	}

	return true;
}
template <typename T>
bool PriQueue<T>::remove(const T& item) {
	if (isEmpty()) return false;

	for (int i = 0; i < count; i++) {
		if (heap[i].item == item) {
			count--;
			if (i < count) { 
				heap[i] = heap[count];
				reheapUp(i);
				reheapDown(i);
			}
			return true;
		}
	}

	return false;
}

// Used by the display (console / GUI). The heap array is not sorted, so we copy
// it and sort the copy by priority (insertion sort, highest first). The heap itself is not changed.
template <typename T>
void PriQueue<T>::toArray(T* arr) const
{
	HeapEntry* copy = new HeapEntry[count > 0 ? count : 1];
	for (int i = 0; i < count; i++)
	{
		HeapEntry current = heap[i];
		int j = i - 1;
		while (j >= 0 && copy[j].priority < current.priority)
		{
			copy[j + 1] = copy[j];
			j--;
		}
		copy[j + 1] = current;
	}
	for (int i = 0; i < count; i++)
		arr[i] = copy[i].item;
	delete[] copy;
}
