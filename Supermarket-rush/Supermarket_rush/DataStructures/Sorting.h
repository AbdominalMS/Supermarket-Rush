#pragma once

// Sorting algorithm for the sort report (implement it yourselves, e.g. merge sort,
// and document its complexity). It sorts an array of POINTERS, so the products
// themselves are never copied and the catalogue is never touched.
//
// lessThan(a, b) returns true if a must come before b.
template <typename T>
void sortArray(T* arr, int n, bool (*lessThan)(const T& a, const T& b));

// TODO: implement sortArray here.
