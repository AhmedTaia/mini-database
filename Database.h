// Ahmed - F2, F6
#ifndef DATABASE_H
#define DATABASE_H

#include <string>
#include <vector>
#include "Record.h"
#include "Index.h"

const int MAX_INDEXES = 10;

// Database holds all the records and all the indexes.
// It loads and saves the file, adds/updates/deletes records (IDs stay
// unique), creates and drops indexes, and updates every index whenever
// a record changes. Since every change goes through here, no index can
// get out of date.
//
// The records are in a vector sorted by ID. The indexes store IDs (not
// positions, because positions move when we delete), and we find a
// record from its ID with binary search.
class Database
{
private:
    std::vector<Record> records;
    std::vector<Index*> indexes;        // only Index*, so we don't care which kind
    std::vector<std::string> comments;  // the # lines from the file, we write them back on save
    std::string fileName;

    int positionOf(int id) const;       // binary search, -1 if it's not there
    void addToIndexes(const Record& r);
    void removeFromIndexes(const Record& r);

public:
    Database();
    ~Database();

    bool load(std::string file, std::string& message);
    bool save(std::string file, std::string& message);
    std::string getFileName() const;

    int size() const;
    const Record* findById(int id) const;
    const std::vector<Record>& getRecords() const;

    bool addRecord(const Record& r, std::string& message);
    bool updateRecord(int id, int field, std::string value, std::string& message);
    bool deleteRecord(int id, std::string& message);

    bool createIndex(std::string type, int field, std::string& message);
    bool dropIndex(std::string type, int field, std::string& message);
    void listIndexes() const;

    // needOrder = true means we need an AVL index.
    // for exact match we'd rather use HASH since it's faster
    Index* findIndex(int field, bool needOrder) const;
    Index* findIndex(int field, std::string type) const;
};

#endif
