// Ahmed - F2, F6
#include "Database.h"
#include "HashIndex.h"
#include "AVLIndex.h"
#include <fstream>
#include <iostream>

using namespace std;

Database::Database()
{
    fileName = "";
}

Database::~Database()
{
    for (int i = 0; i < (int)indexes.size(); i++)
        delete indexes[i];   // virtual destructor so the right one runs
}

// ---- file ----

bool Database::load(string file, string& message)
{
    ifstream in(file);
    if (!in)
    {
        if (fileName.empty())
            fileName = file;   // SAVE can create the file on a fresh start
        message = "could not open " + file;
        return false;
    }
    for (int i = 0; i < (int)records.size(); i++)
        removeFromIndexes(records[i]);
    records.clear();
    comments.clear();
    fileName = file;

    string line;
    int lineNumber = 0, skipped = 0;
    while (getline(in, line))
    {
        lineNumber++;
        line = trim(line);
        if (line.empty())
            continue;
        if (line[0] == '#')
        {
            comments.push_back(line);
            continue;
        }
        if (toLowerCase(line.substr(0, 3)) == "id|")   // skip the column names
            continue;

        Record r;
        string error;
        if (!r.setAll(splitLine(line, '|'), error))
        {
            cout << "  warning: line " << lineNumber << " skipped (" << error << ")" << endl;
            skipped++;
            continue;
        }
        string msg;
        if (!addRecord(r, msg))
        {
            cout << "  warning: line " << lineNumber << " skipped (" << msg << ")" << endl;
            skipped++;
        }
    }
    message = "loaded " + to_string(records.size()) + " records from " + file;
    if (skipped > 0)
        message += " (" + to_string(skipped) + " bad lines skipped)";
    return true;
}

bool Database::save(string file, string& message)
{
    ofstream out(file);
    if (!out)
    {
        message = "could not write to " + file;
        return false;
    }
    for (int i = 0; i < (int)comments.size(); i++)
        out << comments[i] << endl;

    out << FIELD_NAMES[0];
    for (int i = 1; i < NUM_FIELDS; i++)
        out << "|" << FIELD_NAMES[i];
    out << endl;

    for (int i = 0; i < (int)records.size(); i++)
        out << records[i].toLine() << endl;

    out.close();
    if (!out)
    {
        message = "could not finish writing " + file;
        return false;
    }
    message = "saved " + to_string(records.size()) + " records to " + file;
    return true;
}

string Database::getFileName() const
{
    return fileName;
}

// ---- records ----

int Database::size() const
{
    return records.size();
}

const vector<Record>& Database::getRecords() const
{
    return records;
}

int Database::positionOf(int id) const
{
    int low = 0, high = (int)records.size() - 1;
    while (low <= high)
    {
        int mid = (low + high) / 2;
        int midId = records[mid].getId();
        if (midId == id)
            return mid;
        if (midId < id)
            low = mid + 1;
        else
            high = mid - 1;
    }
    return -1;
}

const Record* Database::findById(int id) const
{
    int pos = positionOf(id);
    if (pos == -1)
        return nullptr;
    return &records[pos];
}

void Database::addToIndexes(const Record& r)
{
    for (int i = 0; i < (int)indexes.size(); i++)
        indexes[i]->insert(r.getKey(indexes[i]->getField()), r.getId());
}

void Database::removeFromIndexes(const Record& r)
{
    for (int i = 0; i < (int)indexes.size(); i++)
        indexes[i]->remove(r.getKey(indexes[i]->getField()), r.getId());
}

bool Database::addRecord(const Record& r, string& message)
{
    int id = r.getId();
    if (positionOf(id) != -1)
    {
        message = "a record with ID " + to_string(id) + " already exists (IDs must be unique)";
        return false;
    }
    // find the right spot so the vector stays sorted by ID.
    // we start from the end because new IDs are usually the biggest
    int pos = records.size();
    while (pos > 0 && records[pos - 1].getId() > id)
        pos--;
    records.insert(records.begin() + pos, r);
    addToIndexes(r);
    message = "record " + to_string(id) + " added";
    return true;
}

bool Database::updateRecord(int id, int field, string value, string& message)
{
    int pos = positionOf(id);
    if (pos == -1)
    {
        message = "no record with ID " + to_string(id);
        return false;
    }
    // we don't allow changing the ID, it's easier to delete and add again
    if (field == ID_FIELD)
    {
        message = "the ID cannot be updated (delete the record and add it again)";
        return false;
    }
    Record changed = records[pos];
    if (!changed.setValue(field, value, message))
        return false;

    // take the old values out of every index and put the new ones in.
    // only one field changed but doing all of them keeps the code short
    removeFromIndexes(records[pos]);
    records[pos] = changed;
    addToIndexes(records[pos]);
    message = "record " + to_string(id) + ": " + FIELD_NAMES[field] + " = " + changed.getValue(field);
    return true;
}

bool Database::deleteRecord(int id, string& message)
{
    int pos = positionOf(id);
    if (pos == -1)
    {
        message = "no record with ID " + to_string(id);
        return false;
    }
    removeFromIndexes(records[pos]);
    records.erase(records.begin() + pos);
    message = "record " + to_string(id) + " deleted";
    return true;
}

// ---- indexes ----

Index* Database::findIndex(int field, string type) const
{
    for (int i = 0; i < (int)indexes.size(); i++)
    {
        if (indexes[i]->getField() == field && indexes[i]->getType() == type)
            return indexes[i];
    }
    return nullptr;
}

Index* Database::findIndex(int field, bool needOrder) const
{
    Index* best = nullptr;
    for (int i = 0; i < (int)indexes.size(); i++)
    {
        if (indexes[i]->getField() != field)
            continue;
        if (needOrder && !indexes[i]->supportsOrder())
            continue;
        // for exact match pick the hash one if there is one
        if (best == nullptr || (!needOrder && !indexes[i]->supportsOrder()))
            best = indexes[i];
    }
    return best;
}

bool Database::createIndex(string type, int field, string& message)
{
    type = toLowerCase(type);
    if (type != "hash" && type != "avl")
    {
        message = "index type must be HASH or AVL";
        return false;
    }
    string upper = (type == "hash") ? "HASH" : "AVL";
    if (findIndex(field, upper) != nullptr)
    {
        message = "that index already exists (" + upper + " on " + FIELD_NAMES[field] + ")";
        return false;
    }
    if ((int)indexes.size() >= MAX_INDEXES)
    {
        message = "too many indexes (max " + to_string(MAX_INDEXES) + "), drop one first";
        return false;
    }

    // the only place in the program that knows about HashIndex and AVLIndex
    Index* index;
    if (type == "hash")
        index = new HashIndex(field);
    else
        index = new AVLIndex(field);

    for (int i = 0; i < (int)records.size(); i++)
        index->insert(records[i].getKey(field), records[i].getId());
    indexes.push_back(index);

    message = upper + " index created on " + FIELD_NAMES[field] + " (" +
              to_string(index->distinctKeys()) + " distinct values)";
    return true;
}

bool Database::dropIndex(string type, int field, string& message)
{
    type = toLowerCase(type);
    string upper = (type == "hash") ? "HASH" : (type == "avl" ? "AVL" : "");
    if (upper == "")
    {
        message = "index type must be HASH or AVL";
        return false;
    }
    for (int i = 0; i < (int)indexes.size(); i++)
    {
        if (indexes[i]->getField() == field && indexes[i]->getType() == upper)
        {
            delete indexes[i];
            indexes.erase(indexes.begin() + i);
            message = upper + " index on " + FIELD_NAMES[field] + " removed";
            return true;
        }
    }
    message = "there is no " + upper + " index on " + FIELD_NAMES[field];
    return false;
}

void Database::listIndexes() const
{
    if (indexes.empty())
    {
        cout << "No indexes. Every query will scan all records." << endl;
        return;
    }
    cout << indexes.size() << " index(es):" << endl;
    for (int i = 0; i < (int)indexes.size(); i++)
    {
        cout << "  " << (i + 1) << ". ";
        indexes[i]->printStats();   // calls the Hash or AVL version
    }
}
