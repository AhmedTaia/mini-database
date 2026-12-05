/*
  CSCE 1101 - Assignment 3 - Mini Database
  Our database: Premier League 2023/24 matches

  Team:
    Haneen Zalata - 900241192
    Teya   - 900251753
    Ahmed Taia - 900242349

  Who did what:
    Haneen - Key, Record, HashIndex, Sorter (merge sort)
    Teya   - Index, AVLIndex, the dataset, sample_commands.txt
    Ahmed  - Database, QueryProcessor, main, CMakeLists/README


  ---------------- 1. The dataset (F1) ----------------

  File: matches.txt
  The file has every match of
  the 2023/24 Premier League season, so 380 matches (20 teams, 19 home games
  each). Every match has 14 fields:

    ID           number   match number 1-380 (we added this one)
    Date         text     YYYY-MM-DD
    HomeTeam     text
    AwayTeam     text
    Referee      text
    Result       text     H = home win, D = draw, A = away win
    HomeGoals    number
    AwayGoals    number
    HomeShots    number
    AwayShots    number
    HomeCorners  number
    AwayCorners  number
    HomeYellows  number   yellow cards
    AwayYellows  number

  Source: football-data.co.uk (England -> Premier League 2023/24)
    https://www.football-data.co.uk/mmz4281/2324/E0.csv
    https://www.football-data.co.uk/englandm.php

  How we got it:
  - We wanted a full season that already finished so nothing is missing,
    and a site that gives the real stats so anyone can check them.
  - The CSV has like 100 columns and most of them are betting odds, so we
    only kept the 13 we needed (Date, HomeTeam, AwayTeam, Referee, FTR,
    FTHG, FTAG, HS, AS, HC, AC, HY, AY). We used AI to pull these columns
    out (see AI usage below), then compared the result with the original
    file to make sure nothing changed.
  - We changed the dates from DD/MM/YYYY to YYYY-MM-DD because that way
    sorting them as text also sorts them by date. We also added the ID
    column and gave the columns normal names (FTHG -> HomeGoals etc).
  - We separate values with | instead of a comma, because no team or
    referee name has a | in it. Lines starting with # are comments.
  - Team names are written like the source writes them, e.g. "Man City",
    "Man United", "Nott'm Forest".


  ---------------- 2. How the program works ----------------

  main.cpp        loads the file, then keeps reading commands
  QueryProcessor  reads a command, checks it and runs it
  Database        has all the records and the indexes. adding, updating
                  or deleting a record goes through here so the indexes
                  always get updated too
  Record          one match
  Key             one value (a number or text). it has the comparison
                  operators overloaded so the indexes work for both
  Index           the abstract class (our ADT)
  HashIndex       hash table with linked lists (chaining)
  AVLIndex        AVL tree
  Sorter          merge sort, used when there's no AVL index

  Example: FIND HomeTeam = Arsenal AND HomeGoals >= 3
  QueryProcessor checks if there's an index on HomeTeam or HomeGoals.
  If there is, it gets the matching IDs from the index, then checks the
  other condition on those. If not, it goes through all the records.
  Either way it prints which one it did.

  The Index ADT:

                      Index (abstract)
                      - insert, remove, findEqual    (every index)
                      - findRange, sortedAll, firstK,
                        min/max  (default: not supported)
                            |
               -------------------------
               |                       |
           HashIndex                AVLIndex
           only the basic ones      overrides everything,
                                    supportsOrder() = true

  The Database only has a vector<Index*>, so it never cares which kind
  it's talking to. Only createIndex() makes the actual objects.

  Things a hash index can't do: a hash table has no order, so range,
  sorted, min/max and top-k don't make sense on it. We left those as the
  "not supported" versions from the base class. When there's no AVL index
  the program just scans everything (and sorts with merge sort if needed)
  and tells you it did a full scan. More about this in Index.h.


  ---------------- 3. Feature map ----------------

  (the PDF says F1 to F9 but only has F1-F8, so we used F9 for the sample
   file and the speed test)

  F1  dataset             matches.txt, Database::load, Record::setAll/setValue
  F2  records             Database::addRecord, updateRecord, deleteRecord, save
                          (ADD/UPDATE/DELETE/SAVE commands in QueryProcessor)
  F3  index ADT           Index.h / Index.cpp
  F4  hash index          HashIndex (insert, remove, findEqual, rehash)
  F5  AVL index           AVLIndex (findRange, sortedAll, firstK, minRecords,
                          maxRecords, rebalance, printStructure)
  F6  index management    Database::createIndex, dropIndex, findIndex,
                          addToIndexes, removeFromIndexes
  F7  query language      QueryProcessor (execute, parseConditions,
                          runConditions, cmdHelp, cmdRun)
  F8  user interface      console, main() + operator<< in Record.cpp
  F9  sample file + speed sample_commands.txt, BENCH (QueryProcessor::cmdBench)


  ---------------- 4. Commands ----------------

  Commands aren't case sensitive. Put spaces around = < > etc.
  Row queries can end with LIMIT n. The default is 15 rows, or k rows
  for TOP and BOTTOM.

  FIND field op value [AND field op value]   FIND HomeTeam = Arsenal
     op can be = != < > <= >=               FIND HomeTeam = Liverpool AND HomeGoals >= 3
  RANGE field low high                       RANGE HomeGoals 4 6
  SORT field ASC/DESC                        SORT HomeShots DESC LIMIT 10
  TOP k field                                TOP 5 AwayGoals
  BOTTOM k field                             BOTTOM 3 HomeShots
  MIN field / MAX field                      MAX HomeGoals
  STATS field [WHERE conditions]             STATS HomeGoals WHERE HomeTeam = Arsenal
  GET id                                     GET 42
  LIST [n]                                   LIST 5
  ADD values separated by |                  ADD 381|2024-05-26|Arsenal|Chelsea|M Oliver|H|2|1|15|9|6|3|1|2
  UPDATE id field value                      UPDATE 381 Referee A Taylor
  DELETE id                                  DELETE 381
  SAVE [file]                                SAVE
  CREATE HASH/AVL field                      CREATE HASH HomeTeam
  DROP HASH/AVL field                        DROP HASH HomeTeam
  INDEXES                                    INDEXES
  TREE field                                 TREE HomeTeam
  BENCH field value                          BENCH HomeTeam Arsenal
  FIELDS                                     FIELDS
  RUN file                                   RUN sample_commands.txt
  HELP                                       HELP
  EXIT                                       EXIT


  ---------------- 5. How to run it ----------------

  g++ -std=c++17 -o minidb *.cpp
  ./minidb          (minidb.exe on Windows)

  Or open CMakeLists.txt in Qt Creator and run it from there (it copies
  matches.txt and sample_commands.txt to the build folder).
  It looks for matches.txt in the current folder and then one or two
  folders up, so it should work on any computer.
  Type RUN sample_commands.txt to see everything working.


  ---------------- 6. AI usage ----------------

 Each team member used ChatGPT as a co-pilot strictly for debugging compiler/runtime errors and generating small helper snippets (e.g., [give 1–2 examples like string splitting or input validation]). No core data structures (Hash Table, AVL Tree) or full query logic were generated by AI. Complete AI chat threads for all three team members are included in our submission.
  ---------------- 7. Limitations ----------------

  - only AND between conditions, no OR
  - a query with two conditions only uses one index and checks the other
    condition by hand
  - text search ignores capital letters but has to be the exact name
    ("Man Utd" won't find "Man United")
  - you can't change a record's ID, you have to delete it and add it again
  - TREE only draws trees with 40 nodes or less
  - indexes aren't saved, you create them again each time
  - values can't have a | in them
  - dates only get checked for the YYYY-MM-DD format, so 2024-02-30 is accepted
*/

#include <iostream>
#include <fstream>
#include <string>
#include "Database.h"
#include "QueryProcessor.h"

using namespace std;

// ---- Ahmed: main + console UI (F8) ----

// looks for the data file in a few places, so it works from the
// project folder and from a build folder
string findDataFile(int argc, char* argv[])
{
    if (argc > 1)
        return argv[1];
    const string CANDIDATES[3] = {"matches.txt", "../matches.txt", "../../matches.txt"};
    for (int i = 0; i < 3; i++)
    {
        ifstream test(CANDIDATES[i]);
        if (test)
            return CANDIDATES[i];
    }
    return "matches.txt";
}

int main(int argc, char* argv[])
{
    cout << "=== Mini Database: Premier League 2023/24 ===" << endl;

    Database db;
    string message;
    string file = findDataFile(argc, argv);
    if (db.load(file, message))
        cout << message << endl;
    else
        cout << "Warning: " << message << ". Starting with an empty database (SAVE will create the file)." << endl;

    QueryProcessor qp(db);
    cout << "Type HELP for all commands, RUN sample_commands.txt for a demo, EXIT to quit." << endl;

    string line;
    while (true)
    {
        cout << endl << "db> ";
        if (!getline(cin, line))   // stop if input ends so it doesn't loop forever
            break;
        if (!qp.execute(line))
            break;
    }
    cout << "Bye!" << endl;
    return 0;
}
