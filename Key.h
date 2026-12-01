// Haneen
#ifndef KEY_H
#define KEY_H

#include <string>

// Key holds one value of a field. It can be a number or text.
// We made this class so the same hash table and AVL tree work for
// both kinds of fields. The operators are overloaded so the tree can
// just do a < b without checking the type every time.
class Key
{
private:
    bool numeric;
    double number;
    std::string text;   // the text as it was typed
    std::string lower;  // lowercase version, so "arsenal" matches "Arsenal"

public:
    Key();
    Key(double n);
    Key(std::string t);

    bool isNumeric() const;
    double getNumber() const;
    std::string toString() const;
    std::string hashText() const;   // what the hash function uses

    bool operator==(const Key& other) const;
    bool operator!=(const Key& other) const;
    bool operator<(const Key& other) const;
    bool operator>(const Key& other) const;
    bool operator<=(const Key& other) const;
    bool operator>=(const Key& other) const;
};

std::string toLowerCase(std::string s);

#endif
