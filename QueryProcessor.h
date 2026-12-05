// Ahmed - F7
#ifndef QUERYPROCESSOR_H
#define QUERYPROCESSOR_H

#include <string>
#include <vector>
#include "Database.h"

// one condition like  HomeGoals >= 3
struct Condition
{
    int field;
    std::string op;   // = != < > <= >=
    Key value;
};

// QueryProcessor is our query language. It takes one line, checks it,
// runs it on the database and prints the result, including which
// method it used (an index or a full scan). Any bad input just prints
// an error message so the program never crashes.
class QueryProcessor
{
private:
    Database& db;
    bool runningFile;   // true while RUN is going through a file
    int displayLimit;   // 0 means use the command's default

    bool tokenize(const std::string& line, std::vector<std::string>& tokens) const;
    bool parseConditions(const std::vector<std::string>& t, int start, std::vector<Condition>& conds, std::string& error) const;
    bool parseValue(int field, std::string text, Key& value, std::string& error) const;
    bool matches(const Record& r, const Condition& c) const;
    std::vector<int> runConditions(const std::vector<Condition>& conds, std::string& method) const;
    std::vector<int> scanSorted(int field, bool ascending) const;
    bool getField(std::string name, int& field, bool mustBeNumeric) const;
    void printResults(const std::vector<int>& ids, std::string method) const;
    std::string joinTokens(const std::vector<std::string>& t, int from) const;

    // one function for each command
    void cmdHelp() const;
    void cmdFields() const;
    void cmdList(const std::vector<std::string>& t);
    void cmdGet(const std::vector<std::string>& t);
    void cmdFind(const std::vector<std::string>& t);
    void cmdRange(const std::vector<std::string>& t);
    void cmdSort(const std::vector<std::string>& t);
    void cmdTop(const std::vector<std::string>& t, bool highest);
    void cmdMinMax(const std::vector<std::string>& t, bool wantMin);
    void cmdStats(const std::vector<std::string>& t);
    void cmdAdd(std::string line);
    void cmdUpdate(const std::vector<std::string>& t);
    void cmdDelete(const std::vector<std::string>& t);
    void cmdCreate(const std::vector<std::string>& t);
    void cmdDrop(const std::vector<std::string>& t);
    void cmdTree(const std::vector<std::string>& t);
    void cmdBench(const std::vector<std::string>& t);
    void cmdSave(const std::vector<std::string>& t);
    void cmdRun(const std::vector<std::string>& t);

public:
    QueryProcessor(Database& database);
    bool execute(std::string line);   // returns false on EXIT
};

#endif
