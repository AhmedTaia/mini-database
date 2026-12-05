// Haneen - F4
#include "HashIndex.h"
#include "Record.h"
#include <iostream>

using namespace std;

const int START_CAPACITY = 11;     // small prime number to start with
const double MAX_LOAD = 0.75;

HashIndex::HashIndex(int fieldNumber) : Index(fieldNumber)
{
    capacity = START_CAPACITY;
    count = 0;
    resizes = 0;
    table = new HashNode*[capacity];
    for (int i = 0; i < capacity; i++)
        table[i] = nullptr;
}

HashIndex::~HashIndex()
{
    for (int i = 0; i < capacity; i++)
    {
        HashNode* cur = table[i];
        while (cur != nullptr)
        {
            HashNode* next = cur->next;
            delete cur;
            cur = next;
        }
    }
    delete[] table;
}

string HashIndex::getType() const
{
    return "HASH";
}

// djb2 hash: hash = hash * 33 + each character.
// numbers get hashed as text ("3") so one function works for both.
// it's unsigned so it can't become negative when it gets too big
int HashIndex::hashFunction(const Key& key, int size) const
{
    string s = key.hashText();
    unsigned long h = 5381;
    for (int i = 0; i < (int)s.size(); i++)
        h = h * 33 + (unsigned char)s[i];
    return h % size;
}

// makes a table about double the size and moves every node into it
void HashIndex::rehash()
{
    int newCapacity = capacity * 2 + 1;
    HashNode** newTable = new HashNode*[newCapacity];
    for (int i = 0; i < newCapacity; i++)
        newTable[i] = nullptr;

    for (int i = 0; i < capacity; i++)
    {
        HashNode* cur = table[i];
        while (cur != nullptr)
        {
            HashNode* next = cur->next;
            int b = hashFunction(cur->key, newCapacity);
            cur->next = newTable[b];
            newTable[b] = cur;
            cur = next;
        }
    }
    delete[] table;
    table = newTable;
    capacity = newCapacity;
    resizes++;
}

void HashIndex::insert(const Key& key, int id)
{
    int b = hashFunction(key, capacity);
    for (HashNode* cur = table[b]; cur != nullptr; cur = cur->next)
    {
        if (cur->key == key)   // value is already here, just add the id
        {
            cur->ids.push_back(id);
            return;
        }
    }
    // new value, add a node at the front of the list
    HashNode* node = new HashNode;
    node->key = key;
    node->ids.push_back(id);
    node->next = table[b];
    table[b] = node;
    count++;

    if ((double)count / capacity > MAX_LOAD)
        rehash();
}

void HashIndex::remove(const Key& key, int id)
{
    int b = hashFunction(key, capacity);
    HashNode* prev = nullptr;
    HashNode* cur = table[b];
    while (cur != nullptr && cur->key != key)
    {
        prev = cur;
        cur = cur->next;
    }
    if (cur == nullptr)
        return;

    for (int i = 0; i < (int)cur->ids.size(); i++)
    {
        if (cur->ids[i] == id)
        {
            cur->ids.erase(cur->ids.begin() + i);
            break;
        }
    }
    // no more records with this value, so remove the node
    if (cur->ids.empty())
    {
        if (prev == nullptr)
            table[b] = cur->next;
        else
            prev->next = cur->next;
        delete cur;
        count--;
    }
}

vector<int> HashIndex::findEqual(const Key& key) const
{
    int b = hashFunction(key, capacity);
    for (HashNode* cur = table[b]; cur != nullptr; cur = cur->next)
    {
        if (cur->key == key)
            return cur->ids;
    }
    return vector<int>();
}

int HashIndex::distinctKeys() const
{
    return count;
}

void HashIndex::printStats() const
{
    int used = 0, longest = 0, records = 0;
    for (int i = 0; i < capacity; i++)
    {
        int length = 0;
        for (HashNode* cur = table[i]; cur != nullptr; cur = cur->next)
        {
            length++;
            records += cur->ids.size();
        }
        if (length > 0)
            used++;
        if (length > longest)
            longest = length;
    }
    cout << "HASH index on " << FIELD_NAMES[field] << ": "
         << capacity << " buckets (" << used << " used), "
         << count << " distinct values, " << records << " records, "
         << "load factor " << (double)count / capacity
         << ", longest chain " << longest
         << ", grew " << resizes << " time(s)" << endl;
}
