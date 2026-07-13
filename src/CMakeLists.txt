cmake_minimum_required(VERSION 3.22.1)
project(archiver)

# set(CMAKE_CXX_COMPILER clang++)

# set(CMAKE_CXX_STANDARD 20)


# set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=address -fsanitize=undefined")
    
# set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fsanitize=address -fsanitize=undefined")

# Включаем предупреждения компилятора
# set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic")
# message(STATUS "CMake Compiler: ${CMAKE_CXX_COMPILER}")

add_executable(
        archiver
        archiver.cpp
        trie.h
        trie.cpp
        huffman_algorithm.h
        huffman_algorithm.cpp
        advanced_streams.h
        advanced_streams.cpp
)
