// Haneen
#include "Sorter.h"

using namespace std;

// merges the two sorted halves left..mid and mid+1..right
static void merge(vector<SortItem>& items, int left, int mid, int right, bool ascending)
{
    vector<SortItem> temp;
    int i = left, j = mid + 1;
    while (i <= mid && j <= right)
    {
        // on a tie we take from the left half so the order stays the same
        bool takeLeft;
        if (ascending)
            takeLeft = items[i].key <= items[j].key;
        else
            takeLeft = items[i].key >= items[j].key;

        if (takeLeft)
            temp.push_back(items[i++]);
        else
            temp.push_back(items[j++]);
    }
    while (i <= mid)
        temp.push_back(items[i++]);
    while (j <= right)
        temp.push_back(items[j++]);

    for (int k = 0; k < (int)temp.size(); k++)
        items[left + k] = temp[k];
}

static void mergeSortPart(vector<SortItem>& items, int left, int right, bool ascending)
{
    if (left >= right)
        return;
    int mid = (left + right) / 2;
    mergeSortPart(items, left, mid, ascending);
    mergeSortPart(items, mid + 1, right, ascending);
    merge(items, left, mid, right, ascending);
}

void mergeSort(vector<SortItem>& items, bool ascending)
{
    mergeSortPart(items, 0, (int)items.size() - 1, ascending);
}
