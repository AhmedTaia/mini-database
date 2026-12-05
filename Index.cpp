// Teya - F3
#include "Index.h"
#include <iostream>

using namespace std;

Index::Index(int fieldNumber)
{
    field = fieldNumber;
}

Index::~Index()
{
}

int Index::getField() const
{
    return field;
}

// default versions = not supported (explained in Index.h)
bool Index::supportsOrder() const
{
    return false;
}

vector<int> Index::findRange(const Key&, const Key&, bool, bool) const
{
    return vector<int>();
}

vector<int> Index::sortedAll(bool) const
{
    return vector<int>();
}

vector<int> Index::firstK(int, bool) const
{
    return vector<int>();
}

vector<int> Index::minRecords() const
{
    return vector<int>();
}

vector<int> Index::maxRecords() const
{
    return vector<int>();
}

void Index::printStructure() const
{
    cout << "A " << getType() << " index has no order, so it has no tree to display." << endl;
}
