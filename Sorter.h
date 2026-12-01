// Haneen
#ifndef SORTER_H
#define SORTER_H

#include <vector>
#include "Key.h"

// one thing to sort: a value and the ID of its record
struct SortItem
{
    Key key;
    int id;
};

// our own merge sort since we can't use std::sort.
// we use it when there's no AVL index and the user wants a sorted list
// or top-k. we picked merge sort because it's always O(n log n) and it
// keeps equal values in their original order.
void mergeSort(std::vector<SortItem>& items, bool ascending);

#endif
