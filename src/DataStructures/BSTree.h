#pragma once

// Binary search tree keyed by an int ID.
// Used for the product catalogue (search by ID is the most frequent operation)
// and for looking up customers by ID (Leave / Urgent events).
template <typename T>
class BSTree
{
private:
	struct TreeNode
	{
		int key;
		T item;
		TreeNode* left;
		TreeNode* right;
	};

	TreeNode* root;
	int count;

	void destroy(TreeNode* node);
	void fillArray(TreeNode* node, T* arr, int& index) const;   // in-order

public:
	BSTree() : root(nullptr), count(0) {}
	~BSTree() { /* TODO: destroy(root) */ }
	BSTree(const BSTree<T>&) = delete;
	BSTree<T>& operator=(const BSTree<T>&) = delete;

	bool isEmpty() const;
	int getCount() const;
	bool insert(int key, const T& item);   // false if key already exists
	bool remove(int key, T& removedItem);
	bool find(int key, T& item) const;

	// Copies the stored items (pointers) into arr in key order.
	// arr must have room for getCount() items. Used by sort reports / search by name.
	void toArray(T* arr) const;
};

// TODO: implement BSTree<T> member functions here.
