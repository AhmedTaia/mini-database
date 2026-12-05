// Ahmed - F7
#include "QueryProcessor.h"
#include "Sorter.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <chrono>

using namespace std;

const int DEFAULT_LIMIT = 15;     // rows we show if there's no LIMIT
const int BENCH_REPEATS = 2000;   // one query is too fast to time, so we repeat it

QueryProcessor::QueryProcessor(Database& database) : db(database)
{
    runningFile = false;
    displayLimit = 0;
}

// ---- helpers ----

// splits a line into words by spaces. "text in quotes" stays one word.
bool QueryProcessor::tokenize(const string& line, vector<string>& tokens) const
{
    string cur = "";
    bool inQuotes = false;
    for (int i = 0; i < (int)line.size(); i++)
    {
        char c = line[i];
        if (c == '"')
            inQuotes = !inQuotes;
        else if ((c == ' ' || c == '\t' || c == '\r') && !inQuotes)
        {
            if (!cur.empty())
                tokens.push_back(cur);
            cur = "";
        }
        else
            cur += c;
    }
    if (!cur.empty())
        tokens.push_back(cur);
    return !inQuotes;
}

string QueryProcessor::joinTokens(const vector<string>& t, int from) const
{
    string s = "";
    for (int i = from; i < (int)t.size(); i++)
    {
        if (i > from)
            s += " ";
        s += t[i];
    }
    return s;
}

bool QueryProcessor::getField(string name, int& field, bool mustBeNumeric) const
{
    field = findField(name);
    if (field == -1)
    {
        cout << "Error: unknown field \"" << name << "\". Type FIELDS to see all fields." << endl;
        return false;
    }
    if (mustBeNumeric && !FIELD_IS_NUMERIC[field])
    {
        cout << "Error: " << FIELD_NAMES[field] << " is a text field, this command needs a numeric field." << endl;
        return false;
    }
    return true;
}

bool QueryProcessor::parseValue(int field, string text, Key& value, string& error) const
{
    if (text.empty())
    {
        error = "missing value for " + FIELD_NAMES[field];
        return false;
    }
    if (FIELD_IS_NUMERIC[field])
    {
        double d;
        if (!parseNumber(text, d))
        {
            error = FIELD_NAMES[field] + " is numeric, \"" + text + "\" is not a number";
            return false;
        }
        value = Key(d);
    }
    else
        value = Key(text);
    return true;
}

// reads  field op value [AND field op value ...]  starting from t[start].
// a value can be more than one word (Man City), it goes until the next AND
bool QueryProcessor::parseConditions(const vector<string>& t, int start, vector<Condition>& conds, string& error) const
{
    int i = start;
    while (true)
    {
        if (i + 2 >= (int)t.size())   // need at least: field op value
        {
            error = "incomplete condition, expected: field op value";
            return false;
        }
        Condition c;
        c.field = findField(t[i]);
        if (c.field == -1)
        {
            error = "unknown field \"" + t[i] + "\"";
            return false;
        }
        c.op = t[i + 1];
        if (c.op != "=" && c.op != "!=" && c.op != "<" && c.op != ">" && c.op != "<=" && c.op != ">=")
        {
            error = "unknown operator \"" + c.op + "\" (use = != < > <= >=)";
            return false;
        }
        int j = i + 2;
        string text = "";
        while (j < (int)t.size() && toLowerCase(t[j]) != "and")
        {
            if (!text.empty())
                text += " ";
            text += t[j];
            j++;
        }
        if (!parseValue(c.field, text, c.value, error))
            return false;
        conds.push_back(c);

        if (j >= (int)t.size())
            return true;
        i = j + 1;   // skip the AND
        if (i >= (int)t.size())
        {
            error = "nothing after AND";
            return false;
        }
    }
}

bool QueryProcessor::matches(const Record& r, const Condition& c) const
{
    Key k = r.getKey(c.field);
    if (c.op == "=")  return k == c.value;
    if (c.op == "!=") return k != c.value;
    if (c.op == "<")  return k < c.value;
    if (c.op == ">")  return k > c.value;
    if (c.op == "<=") return k <= c.value;
    return k >= c.value;
}

// this is where queries actually run:
// 1) look for one condition we can answer with an index
//    (= can use any index, < > <= >= need an AVL index).
//    the index gives us a short list of candidates.
// 2) if no index fits, every record is a candidate (full scan).
// 3) check all the conditions on the candidates.
// we only use one index and filter the rest, it's simpler and the first
// index already makes the list much shorter
vector<int> QueryProcessor::runConditions(const vector<Condition>& conds, string& method) const
{
    vector<int> candidates;
    bool usedIndex = false;

    // first try an exact match with an index
    for (int i = 0; i < (int)conds.size() && !usedIndex; i++)
    {
        Index* idx = db.findIndex(conds[i].field, false);
        if (conds[i].op == "=" && idx != nullptr)
        {
            candidates = idx->findEqual(conds[i].value);
            method = idx->getType() + " index on " + FIELD_NAMES[conds[i].field];
            usedIndex = true;
        }
    }
    // then try a range condition with an AVL index
    for (int i = 0; i < (int)conds.size() && !usedIndex; i++)
    {
        string op = conds[i].op;
        Index* idx = db.findIndex(conds[i].field, true);
        if (idx != nullptr && op != "=" && op != "!=")
        {
            bool lowSide = (op == ">" || op == ">=");
            // the filter below takes care of < vs <=
            candidates = idx->findRange(conds[i].value, conds[i].value, lowSide, !lowSide);
            method = idx->getType() + " index on " + FIELD_NAMES[conds[i].field] + " (range)";
            usedIndex = true;
        }
    }

    if (usedIndex)
        method += ", then checked " + to_string(candidates.size()) + " candidate(s) against all conditions";
    else
    {
        const vector<Record>& all = db.getRecords();
        for (int i = 0; i < (int)all.size(); i++)
            candidates.push_back(all[i].getId());
        method = "FULL SCAN of " + to_string(all.size()) + " records (no usable index)";
    }

    vector<int> result;
    for (int i = 0; i < (int)candidates.size(); i++)
    {
        const Record* r = db.findById(candidates[i]);
        bool ok = (r != nullptr);
        for (int c = 0; ok && c < (int)conds.size(); c++)
            ok = matches(*r, conds[c]);
        if (ok)
            result.push_back(candidates[i]);
    }
    return result;
}

// no AVL index, so we put every value + id in a list and merge sort it
vector<int> QueryProcessor::scanSorted(int field, bool ascending) const
{
    const vector<Record>& all = db.getRecords();
    vector<SortItem> items;
    for (int i = 0; i < (int)all.size(); i++)
    {
        SortItem s;
        s.key = all[i].getKey(field);
        s.id = all[i].getId();
        items.push_back(s);
    }
    mergeSort(items, ascending);
    vector<int> ids;
    for (int i = 0; i < (int)items.size(); i++)
        ids.push_back(items[i].id);
    return ids;
}

void QueryProcessor::printResults(const vector<int>& ids, string method) const
{
    cout << "Method: " << method << endl;
    if (ids.empty())
    {
        cout << "No matching records." << endl;
        return;
    }
    printTableHeader();
    int limit = displayLimit == 0 ? DEFAULT_LIMIT : displayLimit;
    int shown = 0;
    for (int i = 0; i < (int)ids.size() && shown < limit; i++)
    {
        const Record* r = db.findById(ids[i]);
        if (r != nullptr)
        {
            cout << *r << endl;   // uses our operator<<
            shown++;
        }
    }
    cout << ids.size() << " record(s) found";
    if ((int)ids.size() > shown)
        cout << ", showing first " << shown << " (add LIMIT n to see more)";
    cout << "." << endl;
}

// ---- the commands ----

void QueryProcessor::cmdHelp() const
{
    cout << "Commands (not case-sensitive, put spaces around = < > etc.):\n"
         << "  QUERIES\n"
         << "  FIND <field> <op> <value> [AND <field> <op> <value> ...]   op: = != < > <= >=\n"
         << "      FIND HomeTeam = Arsenal\n"
         << "      FIND HomeTeam = Man City AND HomeGoals >= 3\n"
         << "  RANGE <field> <low> <high>          RANGE HomeGoals 4 6\n"
         << "  SORT <field> ASC|DESC               SORT HomeShots DESC LIMIT 10\n"
         << "  TOP <k> <field>                     TOP 5 HomeGoals\n"
         << "  BOTTOM <k> <field>                  BOTTOM 5 HomeShots\n"
         << "  MIN <field> / MAX <field>           MAX AwayGoals\n"
         << "  STATS <numField> [WHERE <conditions>]   STATS HomeGoals WHERE HomeTeam = Arsenal\n"
         << "  GET <id>                            GET 42\n"
         << "  LIST [n] (alias SHOW)                LIST 10\n"
         << "  Row queries accept LIMIT <n> (default " << DEFAULT_LIMIT << ", or k for TOP/BOTTOM).\n"
         << "  RECORDS\n"
         << "  ADD <14 values separated by |>      ADD 381|2024-05-26|Arsenal|Chelsea|M Oliver|H|2|1|15|9|6|3|1|2\n"
         << "  UPDATE <id> <field> <value>         UPDATE 381 Referee A Taylor\n"
         << "  DELETE <id>                         DELETE 381\n"
         << "  SAVE [file]                         SAVE   (or SAVE backup.txt)\n"
         << "  INDEXES\n"
         << "  CREATE HASH|AVL <field>             CREATE AVL HomeGoals\n"
         << "  DROP HASH|AVL <field>               DROP HASH Referee\n"
         << "  INDEXES                             list all indexes and their stats\n"
         << "  TREE <field>                        TREE HomeGoals\n"
         << "  BENCH <field> <value>               BENCH HomeTeam Arsenal\n"
         << "  OTHER\n"
         << "  FIELDS                              list all fields\n"
         << "  RUN <file>                          RUN sample_commands.txt\n"
         << "  HELP                                this list\n"
         << "  EXIT (alias QUIT)                    quit (remember to SAVE first)" << endl;
}

void QueryProcessor::cmdFields() const
{
    cout << "Fields:" << endl;
    for (int i = 0; i < NUM_FIELDS; i++)
        cout << "  " << left << setw(13) << FIELD_NAMES[i] << (FIELD_IS_NUMERIC[i] ? "number" : "text") << endl;
}

void QueryProcessor::cmdList(const vector<string>& t)
{
    if (t.size() > 2)
    {
        cout << "Error: usage LIST [n]" << endl;
        return;
    }
    if (t.size() == 2)
    {
        int n;
        if (!parseInt(t[1], n) || n <= 0)
        {
            cout << "Error: n must be a positive whole number" << endl;
            return;
        }
        displayLimit = n;
    }
    vector<int> ids;
    const vector<Record>& all = db.getRecords();
    for (int i = 0; i < (int)all.size(); i++)
        ids.push_back(all[i].getId());
    printResults(ids, "list all records in ID order");
}

void QueryProcessor::cmdGet(const vector<string>& t)
{
    int id;
    if (t.size() != 2 || !parseInt(t[1], id))
    {
        cout << "Error: usage GET <id>   e.g. GET 42" << endl;
        return;
    }
    vector<int> ids;
    if (db.findById(id) != nullptr)
        ids.push_back(id);
    printResults(ids, "binary search on ID (records are kept sorted by ID)");
}

void QueryProcessor::cmdFind(const vector<string>& t)
{
    if (t.size() < 4)
    {
        cout << "Error: usage FIND <field> <op> <value> [AND ...]   e.g. FIND HomeTeam = Arsenal" << endl;
        return;
    }
    vector<Condition> conds;
    string error;
    if (!parseConditions(t, 1, conds, error))
    {
        cout << "Error: " << error << endl;
        return;
    }
    string method;
    vector<int> ids = runConditions(conds, method);
    printResults(ids, method);
}

void QueryProcessor::cmdRange(const vector<string>& t)
{
    if (t.size() != 4)
    {
        cout << "Error: usage RANGE <field> <low> <high>   e.g. RANGE HomeGoals 4 6" << endl;
        return;
    }
    int field;
    if (!getField(t[1], field, false))
        return;
    Key low, high;
    string error;
    if (!parseValue(field, t[2], low, error) || !parseValue(field, t[3], high, error))
    {
        cout << "Error: " << error << endl;
        return;
    }
    if (low > high)
    {
        cout << "Error: low (" << low.toString() << ") is bigger than high (" << high.toString() << ")" << endl;
        return;
    }
    Index* idx = db.findIndex(field, true);
    if (idx != nullptr)
    {
        printResults(idx->findRange(low, high, true, true), "AVL index on " + FIELD_NAMES[field] + " (range search)");
        return;
    }
    vector<int> ids;
    const vector<Record>& all = db.getRecords();
    for (int i = 0; i < (int)all.size(); i++)
    {
        Key k = all[i].getKey(field);
        if (k >= low && k <= high)
            ids.push_back(all[i].getId());
    }
    printResults(ids, "FULL SCAN of " + to_string(all.size()) + " records (no AVL index on " + FIELD_NAMES[field] + ")");
}

void QueryProcessor::cmdSort(const vector<string>& t)
{
    if (t.size() < 2 || t.size() > 3)
    {
        cout << "Error: usage SORT <field> ASC|DESC   e.g. SORT HomeShots DESC" << endl;
        return;
    }
    int field;
    if (!getField(t[1], field, false))
        return;
    bool ascending = true;
    if (t.size() == 3)
    {
        string dir = toLowerCase(t[2]);
        if (dir == "desc")
            ascending = false;
        else if (dir != "asc")
        {
            cout << "Error: direction must be ASC or DESC" << endl;
            return;
        }
    }
    Index* idx = db.findIndex(field, true);
    if (idx != nullptr)
        printResults(idx->sortedAll(ascending), "AVL index on " + FIELD_NAMES[field] + " (in-order traversal, no sorting needed)");
    else
        printResults(scanSorted(field, ascending), "FULL SCAN + merge sort (no AVL index on " + FIELD_NAMES[field] + ")");
}

void QueryProcessor::cmdTop(const vector<string>& t, bool highest)
{
    int k, field;
    if (t.size() != 3 || !parseInt(t[1], k) || k <= 0)
    {
        cout << "Error: usage " << (highest ? "TOP" : "BOTTOM") << " <k> <field>   e.g. TOP 5 HomeGoals  (k > 0)" << endl;
        return;
    }
    if (!getField(t[2], field, false))
        return;
    if (displayLimit == 0)
        displayLimit = k;   // show all k rows unless they wrote LIMIT

    Index* idx = db.findIndex(field, true);
    if (idx != nullptr)
    {
        printResults(idx->firstK(k, !highest), "AVL index on " + FIELD_NAMES[field] + " (stopped after " + to_string(k) + " records)");
        return;
    }
    vector<int> sorted = scanSorted(field, !highest);
    vector<int> ids;
    for (int i = 0; i < k && i < (int)sorted.size(); i++)
        ids.push_back(sorted[i]);
    printResults(ids, "FULL SCAN + merge sort (no AVL index on " + FIELD_NAMES[field] + ")");
}

void QueryProcessor::cmdMinMax(const vector<string>& t, bool wantMin)
{
    int field;
    if (t.size() != 2)
    {
        cout << "Error: usage " << (wantMin ? "MIN" : "MAX") << " <field>   e.g. MAX HomeGoals" << endl;
        return;
    }
    if (!getField(t[1], field, false))
        return;
    Index* idx = db.findIndex(field, true);
    if (idx != nullptr)
    {
        vector<int> ids = wantMin ? idx->minRecords() : idx->maxRecords();
        printResults(ids, "AVL index on " + FIELD_NAMES[field] + (wantMin ? " (leftmost node)" : " (rightmost node)"));
        return;
    }
    // full scan: find the min/max value first, then get every record with it
    const vector<Record>& all = db.getRecords();
    vector<int> ids;
    if (!all.empty())
    {
        Key best = all[0].getKey(field);
        for (int i = 1; i < (int)all.size(); i++)
        {
            Key k = all[i].getKey(field);
            if ((wantMin && k < best) || (!wantMin && k > best))
                best = k;
        }
        for (int i = 0; i < (int)all.size(); i++)
        {
            if (all[i].getKey(field) == best)
                ids.push_back(all[i].getId());
        }
    }
    printResults(ids, "FULL SCAN of " + to_string(all.size()) + " records (no AVL index on " + FIELD_NAMES[field] + ")");
}

void QueryProcessor::cmdStats(const vector<string>& t)
{
    if (t.size() < 2 || (t.size() > 2 && toLowerCase(t[2]) != "where"))
    {
        cout << "Error: usage STATS <numericField> [WHERE <conditions>]   e.g. STATS HomeGoals WHERE HomeTeam = Arsenal" << endl;
        return;
    }
    int field;
    if (!getField(t[1], field, true))
        return;

    vector<int> ids;
    string method;
    if (t.size() == 2)
    {
        const vector<Record>& all = db.getRecords();
        for (int i = 0; i < (int)all.size(); i++)
            ids.push_back(all[i].getId());
        method = "all " + to_string(all.size()) + " records (no condition)";
    }
    else
    {
        vector<Condition> conds;
        string error;
        if (!parseConditions(t, 3, conds, error))
        {
            cout << "Error: " << error << endl;
            return;
        }
        ids = runConditions(conds, method);
    }

    cout << "Method: " << method << endl;
    if (ids.empty())
    {
        cout << FIELD_NAMES[field] << ":  count = 0 (no matching records, no average)" << endl;
        return;
    }
    double sum = 0, mn = 0, mx = 0;
    for (int i = 0; i < (int)ids.size(); i++)
    {
        double v = db.findById(ids[i])->getKey(field).getNumber();
        sum += v;
        if (i == 0 || v < mn) mn = v;
        if (i == 0 || v > mx) mx = v;
    }
    cout << FIELD_NAMES[field] << ":  count = " << ids.size()
         << ",  average = " << fixed << setprecision(2) << sum / ids.size()
         << ",  sum = " << Key(sum).toString()
         << ",  min = " << Key(mn).toString() << ",  max = " << Key(mx).toString() << endl;
    cout.unsetf(ios::fixed);
    cout << setprecision(6);
}

// ADD uses the same | format as the file, so team names with spaces
// work without quotes and you can copy a line straight from the file
void QueryProcessor::cmdAdd(string line)
{
    line = trim(line);
    string::size_type space = line.find_first_of(" \t");
    if (space == string::npos)
    {
        cout << "Error: usage ADD id|date|home|away|referee|result|HG|AG|HS|AS|HC|AC|HY|AY" << endl;
        return;
    }
    Record r;
    string error;
    if (!r.setAll(splitLine(line.substr(space + 1), '|'), error))
    {
        cout << "Error: " << error << endl;
        return;
    }
    if (!db.addRecord(r, error))
    {
        cout << "Error: " << error << endl;
        return;
    }
    cout << "OK: " << error << " (all indexes updated)" << endl;
}

void QueryProcessor::cmdUpdate(const vector<string>& t)
{
    int id, field;
    if (t.size() < 4 || !parseInt(t[1], id))
    {
        cout << "Error: usage UPDATE <id> <field> <value>   e.g. UPDATE 5 HomeGoals 2" << endl;
        return;
    }
    if (!getField(t[2], field, false))
        return;
    string message;
    if (db.updateRecord(id, field, joinTokens(t, 3), message))
        cout << "OK: " << message << " (all indexes updated)" << endl;
    else
        cout << "Error: " << message << endl;
}

void QueryProcessor::cmdDelete(const vector<string>& t)
{
    int id;
    if (t.size() != 2 || !parseInt(t[1], id))
    {
        cout << "Error: usage DELETE <id>   e.g. DELETE 381" << endl;
        return;
    }
    string message;
    if (db.deleteRecord(id, message))
        cout << "OK: " << message << " (all indexes updated)" << endl;
    else
        cout << "Error: " << message << endl;
}

void QueryProcessor::cmdCreate(const vector<string>& t)
{
    int field;
    if (t.size() != 3)
    {
        cout << "Error: usage CREATE HASH|AVL <field>   e.g. CREATE AVL HomeGoals" << endl;
        return;
    }
    if (!getField(t[2], field, false))
        return;
    string message;
    if (db.createIndex(t[1], field, message))
        cout << "OK: " << message << endl;
    else
        cout << "Error: " << message << endl;
}

void QueryProcessor::cmdDrop(const vector<string>& t)
{
    int field;
    if (t.size() != 3)
    {
        cout << "Error: usage DROP HASH|AVL <field>   e.g. DROP HASH Referee" << endl;
        return;
    }
    if (!getField(t[2], field, false))
        return;
    string message;
    if (db.dropIndex(t[1], field, message))
        cout << "OK: " << message << endl;
    else
        cout << "Error: " << message << endl;
}

void QueryProcessor::cmdTree(const vector<string>& t)
{
    int field;
    if (t.size() != 2)
    {
        cout << "Error: usage TREE <field>   e.g. TREE HomeTeam" << endl;
        return;
    }
    if (!getField(t[1], field, false))
        return;
    Index* idx = db.findIndex(field, true);
    if (idx == nullptr)
    {
        cout << "Error: no AVL index on " << FIELD_NAMES[field] << ". Create one with CREATE AVL " << FIELD_NAMES[field] << endl;
        return;
    }
    idx->printStructure();
}

// times the same exact match query with a full scan and with the index
void QueryProcessor::cmdBench(const vector<string>& t)
{
    int field;
    if (t.size() < 3)
    {
        cout << "Error: usage BENCH <field> <value>   e.g. BENCH HomeTeam Arsenal" << endl;
        return;
    }
    if (!getField(t[1], field, false))
        return;
    Key value;
    string error;
    if (!parseValue(field, joinTokens(t, 2), value, error))
    {
        cout << "Error: " << error << endl;
        return;
    }
    Index* idx = db.findIndex(field, false);
    if (idx == nullptr)
    {
        cout << "Error: no index on " << FIELD_NAMES[field] << " to compare with. Create one first." << endl;
        return;
    }

    const vector<Record>& all = db.getRecords();
    int found = 0;
    auto start = chrono::high_resolution_clock::now();
    for (int rep = 0; rep < BENCH_REPEATS; rep++)
    {
        found = 0;
        for (int i = 0; i < (int)all.size(); i++)
        {
            if (all[i].getKey(field) == value)
                found++;
        }
    }
    auto middle = chrono::high_resolution_clock::now();
    int foundIndex = 0;
    for (int rep = 0; rep < BENCH_REPEATS; rep++)
        foundIndex = idx->findEqual(value).size();
    auto end = chrono::high_resolution_clock::now();

    double scanUs = chrono::duration<double, micro>(middle - start).count() / BENCH_REPEATS;
    double indexUs = chrono::duration<double, micro>(end - middle).count() / BENCH_REPEATS;
    cout << fixed << setprecision(3);
    cout << "Exact match " << FIELD_NAMES[field] << " = " << value.toString()
         << " (" << found << " matches, average of " << BENCH_REPEATS << " runs)" << endl;
    cout << "  full scan : " << scanUs << " microseconds per query" << endl;
    cout << "  " << idx->getType() << " index: " << indexUs << " microseconds per query (" << foundIndex << " matches)" << endl;
    if (indexUs > 0)
        cout << "  index was about " << setprecision(1) << scanUs / indexUs << "x faster" << endl;
    cout.unsetf(ios::fixed);
    cout << setprecision(6);
}

void QueryProcessor::cmdSave(const vector<string>& t)
{
    string file = (t.size() >= 2) ? joinTokens(t, 1) : db.getFileName();
    if (file.empty())
    {
        cout << "Error: no file name. Usage SAVE [file]" << endl;
        return;
    }
    string message;
    if (db.save(file, message))
        cout << "OK: " << message << endl;
    else
        cout << "Error: " << message << endl;
}

void QueryProcessor::cmdRun(const vector<string>& t)
{
    if (t.size() < 2)
    {
        cout << "Error: usage RUN <file>   e.g. RUN sample_commands.txt" << endl;
        return;
    }
    // a file that runs itself would never stop, so no RUN inside a file
    if (runningFile)
    {
        cout << "Error: RUN cannot be used inside a command file" << endl;
        return;
    }
    string file = joinTokens(t, 1);
    ifstream in(file);
    if (!in)
    {
        cout << "Error: could not open " << file << endl;
        return;
    }
    runningFile = true;
    string line;
    int count = 0;
    while (getline(in, line))
    {
        line = trim(line);
        if (line.empty() || line[0] == '#')
            continue;
        count++;
        cout << endl << "[" << count << "] > " << line << endl;
        if (!execute(line))   // EXIT in a file just stops the file
            break;
    }
    runningFile = false;
    cout << endl << "Finished running " << count << " command(s) from " << file << endl;
}

// ---- picks which command to run ----

bool QueryProcessor::execute(string line)
{
    line = trim(line);
    if (line.empty())
        return true;

    if (toLowerCase(line.substr(0, line.find_first_of(" \t"))) == "add")
    {
        cmdAdd(line);
        return true;
    }

    vector<string> t;
    if (!tokenize(line, t))
    {
        cout << "Error: missing closing quote" << endl;
        return true;
    }
    if (t.empty())
    {
        cout << "Error: missing command" << endl;
        return true;
    }
    string cmd = toLowerCase(t[0]);

    // Only row queries accept LIMIT. Other commands may use those words as data.
    displayLimit = 0;
    bool rowQuery = cmd == "list" || cmd == "show" || cmd == "get" || cmd == "find" ||
                    cmd == "range" || cmd == "sort" || cmd == "top" || cmd == "bottom" ||
                    cmd == "min" || cmd == "max";
    if (rowQuery && t.size() >= 3 && toLowerCase(t[t.size() - 2]) == "limit")
    {
        int n;
        if (!parseInt(t[t.size() - 1], n) || n <= 0)
        {
            cout << "Error: LIMIT needs a positive whole number" << endl;
            return true;
        }
        displayLimit = n;
        t.pop_back();
        t.pop_back();
    }

    if (t.size() != 1 &&
        (cmd == "help" || cmd == "fields" || cmd == "indexes" || cmd == "exit" || cmd == "quit"))
    {
        cout << "Error: " << t[0] << " takes no arguments" << endl;
        return true;
    }

    if (cmd == "help") cmdHelp();
    else if (cmd == "fields") cmdFields();
    else if (cmd == "list" || cmd == "show") cmdList(t);
    else if (cmd == "get") cmdGet(t);
    else if (cmd == "find") cmdFind(t);
    else if (cmd == "range") cmdRange(t);
    else if (cmd == "sort") cmdSort(t);
    else if (cmd == "top") cmdTop(t, true);
    else if (cmd == "bottom") cmdTop(t, false);
    else if (cmd == "min") cmdMinMax(t, true);
    else if (cmd == "max") cmdMinMax(t, false);
    else if (cmd == "stats") cmdStats(t);
    else if (cmd == "update") cmdUpdate(t);
    else if (cmd == "delete") cmdDelete(t);
    else if (cmd == "create") cmdCreate(t);
    else if (cmd == "drop") cmdDrop(t);
    else if (cmd == "indexes") db.listIndexes();
    else if (cmd == "tree") cmdTree(t);
    else if (cmd == "bench") cmdBench(t);
    else if (cmd == "save") cmdSave(t);
    else if (cmd == "run") cmdRun(t);
    else if (cmd == "exit" || cmd == "quit") return false;
    else
        cout << "Error: unknown command \"" << t[0] << "\". Type HELP to see all commands." << endl;
    return true;
}
