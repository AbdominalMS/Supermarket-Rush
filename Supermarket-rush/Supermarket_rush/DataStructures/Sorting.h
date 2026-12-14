#pragma once

// Sorting algorithm for the sort report (implement it yourselves, e.g. merge sort,
// and document its complexity). It sorts an array of POINTERS, so the products
// themselves are never copied and the catalogue is never touched.
//
// lessThan(a, b) returns true if a must come before b.
//
// Complexity (Merge Sort):
//   Time Complexity:  O(n log n) in best, average, and worst cases.
//   Space Complexity: O(n) auxiliary buffer + O(log n) recursion stack.
//   Stability:        Stable (preserves relative order of equivalent elements).
template <typename T>
void sortArray(T* arr, int n, bool (*lessThan)(const T& a, const T& b));

template <typename T>
void mergeRanges(T* arr, T* temp, int left, int mid, int right, bool (*lessThan)(const T& a, const T& b))
{
	int i = left;
	int j = mid + 1;
	int k = left;

	while (i <= mid && j <= right)
	{
		// Take from the right half only when arr[j] strictly precedes arr[i]
		// so that equivalent elements preserve their original relative order.
		if (lessThan(arr[j], arr[i]))
			temp[k++] = arr[j++];
		else
			temp[k++] = arr[i++];
	}

	while (i <= mid)
		temp[k++] = arr[i++];

	while (j <= right)
		temp[k++] = arr[j++];

	for (int idx = left; idx <= right; ++idx)
		arr[idx] = temp[idx];
}

template <typename T>
void mergeSortRange(T* arr, T* temp, int left, int right, bool (*lessThan)(const T& a, const T& b))
{
	if (left >= right)
		return;

	int mid = left + (right - left) / 2;
	mergeSortRange(arr, temp, left, mid, lessThan);
	mergeSortRange(arr, temp, mid + 1, right, lessThan);
	mergeRanges(arr, temp, left, mid, right, lessThan);
}

template <typename T>
void sortArray(T* arr, int n, bool (*lessThan)(const T& a, const T& b))
{
	if (arr == nullptr || n <= 1 || lessThan == nullptr)
		return;

	T* temp = new T[n];
	mergeSortRange(arr, temp, 0, n - 1, lessThan);
	delete[] temp;
}
