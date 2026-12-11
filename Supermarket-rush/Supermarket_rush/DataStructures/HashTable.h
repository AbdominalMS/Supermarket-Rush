#pragma once

// Hash table with separate chaining, keyed by an int ID.
// Used for the product catalogue (key = product ID) and the customers (key = customer ID).
//
// buckets[i] is the head of a small linked list (a "chain") of every entry whose
// hash(id) == i. Different IDs that land in the same bucket simply share its chain.
//
// The table only stores the items (pointers): it never deletes the products/customers themselves.
template <typename T>
class HashTable
{
private:
	// One entry of a chain.
	struct HashNode
	{
		int id;
		T item;
		HashNode* next;
	};

	HashNode** buckets;   // array of chain heads (nullptr = empty bucket)
	int capacity;         // number of buckets
	int count;            // number of stored entries

	// Which bucket an id belongs to. Works for negative ids too.
	int hash(int id) const
	{
		int index = id % capacity;
		if (index < 0)
			index = index + capacity;
		return index;
	}

	// Called when the table gets too full (more than 3/4 of the bucket count):
	// makes about twice as many buckets and moves every node to its new bucket.
	// The nodes are moved, not copied: no new / delete for them.
	void rehash()
	{
		int oldCapacity = capacity;
		HashNode** oldBuckets = buckets;

		capacity = oldCapacity * 2 + 1;   // stays odd, which spreads ids better than a power of 2
		buckets = new HashNode*[capacity];
		for (int i = 0; i < capacity; i++)
			buckets[i] = nullptr;

		for (int i = 0; i < oldCapacity; i++)
		{
			HashNode* cur = oldBuckets[i];
			while (cur != nullptr)
			{
				HashNode* nextInOldChain = cur->next;

				int index = hash(cur->id);       // new bucket (capacity changed)
				cur->next = buckets[index];      // put it at the front of its new chain
				buckets[index] = cur;

				cur = nextInOldChain;
			}
		}

		delete[] oldBuckets;
	}

public:
	HashTable(int initialCapacity = 17)
	{
		capacity = initialCapacity;
		count = 0;
		buckets = new HashNode*[capacity];
		for (int i = 0; i < capacity; i++)
			buckets[i] = nullptr;
	}

	~HashTable()
	{
		for (int i = 0; i < capacity; i++)
		{
			HashNode* cur = buckets[i];
			while (cur != nullptr)
			{
				HashNode* toDelete = cur;
				cur = cur->next;
				delete toDelete;
			}
		}
		delete[] buckets;
	}

	HashTable(const HashTable<T>&) = delete;
	HashTable<T>& operator=(const HashTable<T>&) = delete;

	bool isEmpty() const
	{
		return count == 0;
	}

	int getCount() const
	{
		return count;
	}

	// O(1) on average. If found, puts the item in "item" and returns true.
	bool find(int id, T& item) const
	{
		HashNode* cur = buckets[hash(id)];
		while (cur != nullptr)
		{
			if (cur->id == id)
			{
				item = cur->item;
				return true;
			}
			cur = cur->next;
		}
		return false;
	}

	// O(1) on average. Returns false (and adds nothing) if the id already exists.
	bool insert(int id, const T& item)
	{
		T existing;
		if (find(id, existing))
			return false;

		if ((count + 1) * 4 > capacity * 3)   // load factor would pass 0.75
			rehash();

		int index = hash(id);
		HashNode* newNode = new HashNode;
		newNode->id = id;
		newNode->item = item;
		newNode->next = buckets[index];       // put it at the front of its chain
		buckets[index] = newNode;
		count++;
		return true;
	}

	// O(1) on average. If found, puts the removed item in "item" and returns true.
	bool remove(int id, T& item)
	{
		int index = hash(id);
		HashNode* cur = buckets[index];
		HashNode* prev = nullptr;

		while (cur != nullptr)
		{
			if (cur->id == id)
			{
				if (prev == nullptr)              // it is the first node of the chain
					buckets[index] = cur->next;
				else                              // skip over it
					prev->next = cur->next;

				item = cur->item;
				delete cur;
				count--;
				return true;
			}
			prev = cur;
			cur = cur->next;
		}
		return false;
	}

	// O(n + capacity). Copies every item into arr (in no particular order).
	// arr must have room for getCount() items.
	// Used by: find by name, sort report (sort the array afterwards), and deleting everything at the end.
	void toArray(T* arr) const
	{
		int k = 0;
		for (int i = 0; i < capacity; i++)
		{
			HashNode* cur = buckets[i];
			while (cur != nullptr)
			{
				arr[k] = cur->item;
				k++;
				cur = cur->next;
			}
		}
	}
};
