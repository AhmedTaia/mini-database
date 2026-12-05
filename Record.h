// Haneen - F1 (record format)
#ifndef RECORD_H
#define RECORD_H

#include <string>
#include <vector>
#include <iostream>
#include "Key.h"

// the fields of one match. these are constants so they're allowed
// to be global. having them in one list means we only change one place
// if we add a field.
const int NUM_FIELDS = 14;
const int ID_FIELD = 0;

const std::string FIELD_NAMES[NUM_FIELDS] = {
    "ID", "Date", "HomeTeam", "AwayTeam", "Referee", "Result",
    "HomeGoals", "AwayGoals", "HomeShots", "AwayShots",
    "HomeCorners", "AwayCorners", "HomeYellows", "AwayYellows"
};

const bool FIELD_IS_NUMERIC[NUM_FIELDS] = {
    true, false, false, false, false, false,
    true, true, true, true, true, true, true, true
};

// how wide each column is when we print a table
const int FIELD_WIDTH[NUM_FIELDS] = {
    5, 11, 16, 16, 13, 4, 4, 4, 4, 4, 4, 4, 4, 4
};

// Record is one match. We keep every value as a string in a vector
// (position = field number) and only turn it into a number when we
// need a Key. This made loading and saving the file a lot easier.
class Record
{
private:
    std::vector<std::string> values;

public:
    Record();

    // fills the record from a list of values, returns false if one is wrong
    bool setAll(std::vector<std::string> parts, std::string& error);

    int getId() const;
    std::string getValue(int field) const;
    bool setValue(int field, std::string value, std::string& error);
    Key getKey(int field) const;
    std::string toLine() const;   // the line we write in the file
};

// so we can do cout << record
std::ostream& operator<<(std::ostream& out, const Record& r);
void printTableHeader();

// small helpers we use everywhere
int findField(std::string name);   // returns -1 if the field doesn't exist
bool parseNumber(std::string s, double& result);
bool parseInt(std::string s, int& result);
std::vector<std::string> splitLine(std::string line, char sep);
std::string trim(std::string s);

#endif
