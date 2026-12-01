// Haneen - F4
#ifndef HASHINDEX_H
#define HASHINDEX_H

#include "Index.h"

// one node in a bucket's linked list.
// we make one node for each different value and put all the record IDs
// with that value in ids. so 19 Arsenal games = 1 node with 19 IDs,
// which keeps the lists short.
struct HashNode
{
    Key key;
    std::vector<int> ids;
    HashNode* next;
};

// HashIndex is an index made with our own hash table (an array of
// linked lists, like in the lecture). Exact match is O(1) on average.
// It works for text and numbers because we hash the Key as text.
// When the table gets more than 75% full it doubles in size (rehash).
class HashIndex : public Index
{
private:
    HashNode** table;
    int capacity;     // number of buckets
    int count;        // number of nodes (different values)
    int resizes;      // how many times it grew

    int hashFunction(const Key& key, int size) const;
    void rehash();

public:
    HashIndex(int fieldNumber);
    ~HashIndex();

    std::string getType() const;
    void insert(const Key& key, int id);
    void remove(const Key& key, int id);
    std::vector<int> findEqual(const Key& key) const;
    int distinctKeys() const;
    void printStats() const;
    // we don't override the ordered functions on purpose (see Index.h)
};

#endif
