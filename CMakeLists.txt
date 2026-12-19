cmake_minimum_required(VERSION 4.1)
project(MiniGit)

set(CMAKE_CXX_STANDARD 20)

# باعث می‌شود فایل‌های داخل پوشه tests هم بتوانند هدرهای ریشه را مستقیم include کنند
include_directories(${CMAKE_SOURCE_DIR})

add_executable(MiniGit
        main.cpp
        FileMetaData.cpp
        FileSystemUtils.cpp
)

# for testing
add_executable(test_fs
        tests/test_fs.cpp
        FileMetaData.cpp
        FileSystemUtils.cpp
)
