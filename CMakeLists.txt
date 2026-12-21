cmake_minimum_required(VERSION 4.1)
project(MiniGit)

set(CMAKE_CXX_STANDARD 20)

# باعث می‌شود فایل‌های داخل پوشه tests هم بتوانند هدرهای ریشه را مستقیم include کنند
include_directories(${CMAKE_SOURCE_DIR})

add_executable(MiniGit
        main.cpp
        FileMetaData.cpp
        FileSystemUtils.cpp
        Queue.cpp
        Stack.h
        Storage.cpp
        Types.h
)

# for testing
add_executable(test_fs
        tests/test_fs.cpp
        FileMetaData.cpp
        FileSystemUtils.cpp
)

add_executable(test_queue
        tests/test_queue.cpp
        FileMetaData.cpp
        Queue.cpp
)

add_executable(test_stack
        tests/test_stack.cpp
        FileMetaData.cpp
        Queue.cpp
)

add_executable(test_storage
        tests/test_storage.cpp
        FileMetaData.cpp
        FileSystemUtils.cpp
        Queue.cpp
        Storage.cpp
)
