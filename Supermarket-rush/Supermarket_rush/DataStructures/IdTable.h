#pragma once

// Direct-address table: the ID is the index. slots[id] = item, or nullptr if empty.
// Used for the product catalogue (key = product ID) and the customers (key = customer ID).
template <typename T>
class IdTable
{
private:
	T* slots;
	int capacity;  
	int count;      

	// Makes the array big enough to hold "id".
	void growTo(int id)
	{
		int newCapacity = capacity * 2;
		while (newCapacity <= id)
			newCapacity = newCapacity * 2;

		T* newSlots = new T[newCapacity];
		for (int i = 0; i < newCapacity; i++)
		{
			if (i < capacity)
				newSlots[i] = slots[i];
			else
				newSlots[i] = nullptr;
		}

		delete[] slots;
		slots = newSlots;
		capacity = newCapacity;
	}

public:
	IdTable(int initialCapacity = 16)
	{
		capacity = initialCapacity;
		count = 0;
		slots = new T[capacity];
		for (int i = 0; i < capacity; i++)
			slots[i] = nullptr;
	}

	~IdTable()
	{
		delete[] slots;
	}

	IdTable(const IdTable<T>&) = delete;
	IdTable<T>& operator=(const IdTable<T>&) = delete;

	bool isEmpty() const
	{
		return count == 0;
	}

	int getCount() const
	{
		return count;
	}

	bool find(int id, T& item) const
	{
		if (id < 0 || id >= capacity)       // outside the table: cannot exist
			return false;
		if (slots[id] == nullptr)           // empty slot: does not exist
			return false;

		item = slots[id];
		return true;
	}

	bool insert(int id, const T& item)
	{
		if (id < 0)
			return false;
		if (id >= capacity)
			growTo(id);
		if (slots[id] != nullptr)           // duplicate ID
			return false;

		slots[id] = item;
		count++;
		return true;
	}

	bool remove(int id, T& item)
	{
		if (!find(id, item))
			return false;

		slots[id] = nullptr;
		count--;
		return true;
	}

	void toArray(T* arr) const
	{
		int k = 0;
		for (int i = 0; i < capacity; i++)
		{
			if (slots[i] != nullptr)
			{
				arr[k] = slots[i];
				k++;
			}
		}
	}
};
