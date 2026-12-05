# Mini Database - Premier League 2023/24

CSCE 1101 Assignment 3. Haneen (900241192), Teya (900251753), Ahmed (9002422349).

A console database of all 380 Premier League 2023/24 matches with our own
hash index and AVL index, and a small query language.

## Build and run
```
g++ -std=c++17 -O2 -o minidb *.cpp
./minidb
```
Or open `CMakeLists.txt` in Qt Creator / CLion and run.

Inside the program type `HELP`, or `RUN sample_commands.txt` for a full demo.

Full design notes (dataset, sources, class diagram, feature map, command
reference, limitations) are in the header comment of `main.cpp`.

Data source: https://www.football-data.co.uk/mmz4281/2324/E0.csv
