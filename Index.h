// Teya - F3
#ifndef INDEX_H
#define INDEX_H

#include <string>
#include <vector>
#include "Key.h"

// Index is our ADT, the abstract base class for every kind of index.
// An index is built on one field. It takes a value of that field and
// gives back the IDs of all the records with that value (a list, since
// lots of records can have the same value, like 19 Arsenal home games).
//
// The rest of the program only uses Index* so it doesn't care if it's
// a HashIndex or an AVLIndex (polymorphism). We could add another kind
// of index later without changing the Database or the queries.
//
// What about things a hash table can't do?
// A hash table has no order, so it can't do range, sorted, min/max or
// top-k in a fast way. So we split the functions in two groups:
//  1) the basic ones (insert, remove, findEqual...) are pure virtual,
//     so every index has to write them.
//  2) the "ordered" ones have a default version here that returns
//     nothing, and supportsOrder() returns false. Only AVLIndex
//     overrides them.
// Before using an ordered function the program checks supportsOrder().
// If it's false it just scans all the records and says so.
// We didn't make the hash index sort its whole table to fake it, because
// that would be slower than a normal scan but still look like an index.
class Index
{
protected:
    int field;   // the field this index is on

public:
    Index(int fieldNumber);
    virtual ~Index();

    int getField() const;

    // basic functions, every index has these
    virtual std::string getType() const = 0;            // "HASH" or "AVL"
    virtual void insert(const Key& key, int id) = 0;
    virtual void remove(const Key& key, int id) = 0;
    virtual std::vector<int> findEqual(const Key& key) const = 0;
    virtual int distinctKeys() const = 0;
    virtual void printStats() const = 0;

    // ordered functions, only for indexes that keep things in order
    virtual bool supportsOrder() const;
    // hasLow / hasHigh = false means no limit on that side (for > and <)
    virtual std::vector<int> findRange(const Key& low, const Key& high, bool hasLow, bool hasHigh) const;
    virtual std::vector<int> sortedAll(bool ascending) const;
    virtual std::vector<int> firstK(int k, bool lowest) const;   // top-k / bottom-k
    virtual std::vector<int> minRecords() const;
    virtual std::vector<int> maxRecords() const;
    virtual void printStructure() const;
};

#endif
