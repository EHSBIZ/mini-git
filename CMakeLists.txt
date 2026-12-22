cmake_minimum_required(VERSION 4.1)
project(MiniGit)

set(CMAKE_CXX_STANDARD 20)
include_directories(include)

# باعث می‌شود فایل‌های داخل پوشه tests هم بتوانند هدرهای ریشه را مستقیم include کنند
include_directories(${CMAKE_SOURCE_DIR}/include)

add_executable(MiniGit
        src/FileMetaData.cpp
        src/FileSystemUtils.cpp
        src/Queue.cpp
        src/Storage.cpp
        src/Cli.cpp
        src/CommitList.cpp
        src/main.cpp
        src/IgnoreManager.cpp
)

# for testing
add_executable(test_fs
        tests/test_fs.cpp
        src/FileMetaData.cpp
        src/FileSystemUtils.cpp
)

add_executable(test_queue
        tests/test_queue.cpp
        src/FileMetaData.cpp
        src/Queue.cpp
)

add_executable(test_stack
        tests/test_stack.cpp
        src/FileMetaData.cpp
        src/Queue.cpp
)

add_executable(test_storage
        tests/test_storage.cpp
        src/FileMetaData.cpp
        src/FileSystemUtils.cpp
        src/Queue.cpp
        src/Storage.cpp
)


add_executable(test_ignore
        tests/test_ignore.cpp
        src/IgnoreManager.cpp
)

add_executable(test_gc
        tests/test_gc.cpp
        src/FileMetaData.cpp
        src/FileSystemUtils.cpp
        src/Queue.cpp
        src/Storage.cpp
)
