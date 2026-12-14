#pragma once

// Binary search tree keyed by an int ID.
// Used for the product catalogue (key = product ID) and the customers (key = customer ID).
//
// The rule: for every node, smaller IDs are in its left subtree, bigger IDs in its right subtree.
// The tree only stores the items (pointers): it never deletes the products/customers themselves.
template <typename T>
class BSTree
{
private:
	struct BSTNode
	{
		int id;
		T item;
		BSTNode* left;
		BSTNode* right;
	};

	BSTNode* root;
	int count;

	BSTNode* makeNode(int id, const T& item)
	{
		BSTNode* n = new BSTNode;
		n->id = id;
		n->item = item;
		n->left = nullptr;
		n->right = nullptr;
		return n;
	}

	BSTNode* insert(BSTNode* node, int id, const T& item)
	{
		if (node == nullptr)                 // empty spot found: put the new node here
			return makeNode(id, item);

		if (id < node->id)
			node->left = insert(node->left, id, item);
		else
			node->right = insert(node->right, id, item);

		return node;                         // this node stays where it was
	}

	
	BSTNode* findMin(BSTNode* node)
	{
		while (node->left != nullptr)
			node = node->left;
		return node;
	}

	
	BSTNode* remove(BSTNode* node, int id)
	{
		if (node == nullptr)
			return nullptr;

		if (id < node->id)
		{
			node->left = remove(node->left, id);
			return node;
		}
		if (id > node->id)
		{
			node->right = remove(node->right, id);
			return node;
		}

		// id == node->id: this is the node to remove

		// Case 1 & 2: zero or one child -> the child takes this node's place
		if (node->left == nullptr)
		{
			BSTNode* child = node->right;
			delete node;
			return child;
		}
		if (node->right == nullptr)
		{
			BSTNode* child = node->left;
			delete node;
			return child;
		}

		// Case 3: two children -> copy the successor here, then remove the successor
		BSTNode* successor = findMin(node->right);
		node->id = successor->id;
		node->item = successor->item;
		node->right = remove(node->right, successor->id);
		return node;
	}

	// In-order (left, root, right): fills arr in ascending id order.
	// Returns the next free index in arr.
	int toArray(BSTNode* node, T* arr, int index) const
	{
		if (node == nullptr)
			return index;

		index = toArray(node->left, arr, index);
		arr[index] = node->item;
		index = index + 1;
		index = toArray(node->right, arr, index);
		return index;
	}

	// Post-order (children first, then me), so we never lose the children.
	void clear(BSTNode* node)
	{
		if (node == nullptr)
			return;

		clear(node->left);
		clear(node->right);
		delete node;
	}

public:
	BSTree()
	{
		root = nullptr;
		count = 0;
	}

	~BSTree()
	{
		clear(root);
	}

	BSTree(const BSTree<T>&) = delete;
	BSTree<T>& operator=(const BSTree<T>&) = delete;

	bool isEmpty() const
	{
		return root == nullptr;
	}

	int getCount() const
	{
		return count;
	}

	// Looks for "id". If found, puts the item in "item" and returns true.
	bool find(int id, T& item) const
	{
		BSTNode* cur = root;
		while (cur != nullptr)
		{
			if (id == cur->id)
			{
				item = cur->item;
				return true;
			}
			else if (id < cur->id)
				cur = cur->left;
			else
				cur = cur->right;
		}
		return false;
	}

	// Returns false (and adds nothing) if the id already exists.
	bool insert(int id, const T& item)
	{
		T existing;
		if (find(id, existing))
			return false;

		root = insert(root, id, item);
		count++;
		return true;
	}

	// If found, puts the removed item in "item" and returns true.
	bool remove(int id, T& item)
	{
		if (!find(id, item))
			return false;

		root = remove(root, id);
		count--;
		return true;
	}

	// Copies every item into arr, sorted by id. arr must have room for getCount() items.
	void toArray(T* arr) const
	{
		toArray(root, arr, 0);
	}
};
