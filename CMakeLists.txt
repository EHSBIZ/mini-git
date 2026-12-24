cmake_minimum_required(VERSION 3.16)
project(MiniGit)
enable_testing()

set(CMAKE_CXX_STANDARD 20)
include_directories(include)

# باعث می‌شود فایل‌های داخل پوشه tests هم بتوانند هدرهای ریشه را مستقیم include کنند
include_directories(${CMAKE_SOURCE_DIR}/include)

add_executable(MiniGit
        src/FileMetaData.cpp
        src/FileSystemUtils.cpp
        src/Queue.cpp
        src/Storage.cpp
        src/DeltaEngine.cpp
        src/Cli.cpp
        src/CommitList.cpp
        src/Sorting.cpp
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
        src/DeltaEngine.cpp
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
        src/DeltaEngine.cpp
)

add_executable(test_merge
        tests/test_merge.cpp
        src/CommitList.cpp
        src/Queue.cpp
        src/FileMetaData.cpp
)

add_executable(test_cli
        tests/test_cli.cpp
        src/FileMetaData.cpp
        src/FileSystemUtils.cpp
        src/Queue.cpp
        src/Storage.cpp
        src/DeltaEngine.cpp
        src/Cli.cpp
        src/CommitList.cpp
        src/Sorting.cpp
        src/IgnoreManager.cpp
)

add_executable(test_sorting
        tests/test_sorting.cpp
        src/Sorting.cpp
        src/FileMetaData.cpp
)

add_executable(test_delta
        tests/test_delta.cpp
        src/DeltaEngine.cpp
        src/FileMetaData.cpp
        src/FileSystemUtils.cpp
        src/Queue.cpp
        src/Storage.cpp
)

add_test(NAME fs COMMAND test_fs)
add_test(NAME queue COMMAND test_queue)
add_test(NAME stack COMMAND test_stack)
add_test(NAME storage COMMAND test_storage)
add_test(NAME ignore COMMAND test_ignore)
add_test(NAME gc COMMAND test_gc)
add_test(NAME merge COMMAND test_merge)
add_test(NAME cli COMMAND test_cli)
add_test(NAME sorting COMMAND test_sorting)
add_test(NAME delta COMMAND test_delta)
