// Haneen - F1 (record format)
#include "Record.h"
#include <iomanip>

using namespace std;

string trim(string s)
{
    int start = 0;
    while (start < (int)s.size() && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r'))
        start++;
    int end = (int)s.size() - 1;
    while (end >= start && (s[end] == ' ' || s[end] == '\t' || s[end] == '\r'))
        end--;
    return s.substr(start, end - start + 1);
}

vector<string> splitLine(string line, char sep)
{
    vector<string> parts;
    string current = "";
    for (int i = 0; i < (int)line.size(); i++)
    {
        if (line[i] == sep)
        {
            parts.push_back(trim(current));
            current = "";
        }
        else
            current += line[i];
    }
    parts.push_back(trim(current));
    return parts;
}

// checks every character so something like "12abc" is not accepted
bool parseNumber(string s, double& result)
{
    s = trim(s);
    if (s.empty() || s.size() > 15)
        return false;
    int i = 0;
    if (s[0] == '-' || s[0] == '+')
        i++;
    bool digits = false, dot = false;
    for (; i < (int)s.size(); i++)
    {
        if (s[i] >= '0' && s[i] <= '9')
            digits = true;
        else if (s[i] == '.' && !dot)
            dot = true;
        else
            return false;
    }
    if (!digits)
        return false;
    result = stod(s);
    return true;
}

bool parseInt(string s, int& result)
{
    double d;
    if (!parseNumber(s, d))
        return false;
    if (d > 1000000000 || d < -1000000000 || d != (int)d)
        return false;
    result = (int)d;
    return true;
}

int findField(string name)
{
    name = toLowerCase(trim(name));
    for (int i = 0; i < NUM_FIELDS; i++)
    {
        if (toLowerCase(FIELD_NAMES[i]) == name)
            return i;
    }
    return -1;
}

Record::Record()
{
    for (int i = 0; i < NUM_FIELDS; i++)
        values.push_back("");
}

bool Record::setAll(vector<string> parts, string& error)
{
    if ((int)parts.size() != NUM_FIELDS)
    {
        error = "expected " + to_string(NUM_FIELDS) + " values but got " + to_string(parts.size());
        return false;
    }
    // check all values on a copy first so a bad value doesn't half change the record
    Record temp;
    for (int i = 0; i < NUM_FIELDS; i++)
    {
        if (!temp.setValue(i, parts[i], error))
            return false;
    }
    values = temp.values;
    return true;
}

bool Record::setValue(int field, string value, string& error)
{
    value = trim(value);
    if (field < 0 || field >= NUM_FIELDS)
    {
        error = "unknown field";
        return false;
    }
    if (value.empty())
    {
        error = FIELD_NAMES[field] + " cannot be empty";
        return false;
    }
    // | separates the values in our file so it can't be inside a value
    if (value.find('|') != string::npos)
    {
        error = "values cannot contain the | character";
        return false;
    }
    if (field == ID_FIELD)
    {
        int id;
        if (!parseInt(value, id) || id <= 0)
        {
            error = "ID must be a positive whole number";
            return false;
        }
        value = to_string(id);
    }
    else if (FIELD_IS_NUMERIC[field])
    {
        double d;
        if (!parseNumber(value, d) || d < 0)
        {
            error = FIELD_NAMES[field] + " must be a number >= 0 (got \"" + value + "\")";
            return false;
        }
        // Keep the validated decimal text so saving and reading it back
        // cannot round it or introduce exponent notation.
    }
    else if (field == 5) // Result
    {
        value = toLowerCase(value);
        if (value != "h" && value != "d" && value != "a")
        {
            error = "Result must be H, D or A";
            return false;
        }
        value[0] = value[0] - 'a' + 'A';
    }
    else if (field == 1) // Date has to be YYYY-MM-DD so sorting it as text works
    {
        bool ok = value.size() == 10 && value[4] == '-' && value[7] == '-';
        for (int i = 0; ok && i < 10; i++)
        {
            if (i != 4 && i != 7 && (value[i] < '0' || value[i] > '9'))
                ok = false;
        }
        if (!ok)
        {
            error = "Date must be written as YYYY-MM-DD";
            return false;
        }
    }
    values[field] = value;
    return true;
}

int Record::getId() const
{
    int id = 0;
    parseInt(values[ID_FIELD], id);
    return id;
}

string Record::getValue(int field) const
{
    return values[field];
}

Key Record::getKey(int field) const
{
    if (FIELD_IS_NUMERIC[field])
    {
        double d = 0;
        parseNumber(values[field], d);
        return Key(d);
    }
    return Key(values[field]);
}

string Record::toLine() const
{
    string line = values[0];
    for (int i = 1; i < NUM_FIELDS; i++)
        line += "|" + values[i];
    return line;
}

void printTableHeader()
{
    // short names so the table fits on the screen
    const string SHORT[NUM_FIELDS] = {"ID", "Date", "Home", "Away", "Referee", "Res",
                                      "HG", "AG", "HS", "AS", "HC", "AC", "HY", "AY"};
    int total = 0;
    for (int i = 0; i < NUM_FIELDS; i++)
    {
        cout << left << setw(FIELD_WIDTH[i]) << SHORT[i];
        total += FIELD_WIDTH[i];
    }
    cout << endl << string(total, '-') << endl;
}

ostream& operator<<(ostream& out, const Record& r)
{
    for (int i = 0; i < NUM_FIELDS; i++)
    {
        string v = r.getValue(i);
        if (!FIELD_IS_NUMERIC[i] && (int)v.size() >= FIELD_WIDTH[i])
            v = v.substr(0, FIELD_WIDTH[i] - 1);
        int width = FIELD_WIDTH[i];
        if ((int)v.size() >= width)
            width = (int)v.size() + 1;
        out << left << setw(width) << v;
    }
    return out;
}
