cmake_minimum_required(VERSION 3.10)
project(MiniDatabase CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(minidb
    main.cpp
    Key.cpp
    Record.cpp
    Index.cpp
    HashIndex.cpp
    AVLIndex.cpp
    Sorter.cpp
    Database.cpp
    QueryProcessor.cpp
)

# copy the data + sample commands next to the program so it runs from the build folder
configure_file(${CMAKE_SOURCE_DIR}/matches.txt ${CMAKE_BINARY_DIR}/matches.txt COPYONLY)
configure_file(${CMAKE_SOURCE_DIR}/sample_commands.txt ${CMAKE_BINARY_DIR}/sample_commands.txt COPYONLY)
