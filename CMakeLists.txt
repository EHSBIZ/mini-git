cmake_minimum_required(VERSION 4.1)
project(MiniGit)

set(CMAKE_CXX_STANDARD 20)

add_executable(MiniGit main.cpp
        FileMetaData.cpp)
