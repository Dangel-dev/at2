cmake_minimum_required(VERSION 3.14)
project(regexDFA CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static-libgcc -static-libstdc++")

add_library(regexDFA
    src/Regex.cpp
    src/AST.cpp
    src/Parser.cpp
    src/Graphviz.cpp
    src/DFA.cpp
    src/NFA.cpp
)
target_include_directories(regexDFA PUBLIC include)

# Tests
enable_testing()

include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
)
# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(regexDFA_tests
    tests/test_parser.cpp
    tests/test_dfa.cpp
    tests/test_minimize.cpp
    tests/test_fuzz.cpp
    tests/test_operations.cpp
    tests/test_nfa.cpp
    tests/test_search.cpp
)
target_link_libraries(regexDFA_tests PRIVATE regexDFA gtest_main)

include(GoogleTest)
gtest_discover_tests(regexDFA_tests)

# Interactive shell
add_executable(regexDFA_shell src/main.cpp)
target_link_libraries(regexDFA_shell PRIVATE regexDFA)
