//
// Created by Nikan on 12/19/2026.
//
#include "FileSystemUtils.h"
#include <iostream>
#include <cstdio>
#include <filesystem>

using namespace std;
namespace fs = std::filesystem;

// تابع کمکی ساده برای نمایش نتیجه هر تست
void check(bool condition, const string& testName) {
    if (condition) {
        cout << "[PASS] " << testName << endl;
    } else {
        cout << "[FAIL] " << testName << endl;
    }
}

// تابع کمکی برای ساخت یک فایل موقت با محتوای دلخواه
void createDummyFile(const string& fileName, const string& content) {
    FILE* f = fopen(fileName.c_str(), "wb");
    if (f != nullptr) {
        fputs(content.c_str(), f);
        fclose(f);
    }
}

int main() {
    string tempFile = "temp_test_file.txt";

    // پاکسازی آثار تست‌های قبلی برای شروع تمیز
    fs::remove_all(".minigit");
    remove(tempFile.c_str());

    cout << "--- Running FileSystemUtils Tests ---" << endl;

    // 1. تست‌های مخزن .minigit
    check(repoExists() == false, "Repo should not exist initially");
    check(createRepo() == true, "createRepo() creates .minigit first time");
    check(repoExists() == true, "repoExists() is true after creation");
    check(createRepo() == false, "createRepo() returns false if already exists");

    // 2. تست‌های حالت خطا
    check(fileExists("no_such_file.txt") == false, "Non-existent file returns false");
    check(getFileSize("no_such_file.txt") == -1, "Non-existent file size is -1");
    check(calculateChecksum("no_such_file.txt") == "", "Non-existent checksum is empty");
    check(fileExists(".minigit") == false, "Directory should not count as regular file");

    // 3. تست فایل واقعی، حجم و چک‌سام
    createDummyFile(tempFile, "abc"); // دقیقا 3 بایت
    check(fileExists(tempFile) == true, "Dummy file exists");
    check(getFileSize(tempFile) == 3, "Dummy file size is 3 bytes");

    string cs1 = calculateChecksum(tempFile);
    string cs2 = calculateChecksum(tempFile);
    check(cs1 != "" && cs1 == cs2, "Checksum is consistent for unchanged file");

    // تغییر محتوای فایل و بررسی عوض شدن حجم و چک‌سام
    createDummyFile(tempFile, "abcd"); // حالا 4 بایت
    string cs3 = calculateChecksum(tempFile);
    check(getFileSize(tempFile) == 4, "Updated file size is 4 bytes");
    check(cs3 != cs1, "Checksum changes when file content changes");

    // 4. تست ساخت کامل FileMeta
    FileMeta meta = getFileMeta(tempFile);
    check(meta.getPath() == tempFile, "FileMeta path matches");
    check(meta.getSize() == 4, "FileMeta size matches");
    check(meta.getChecksum() == cs3, "FileMeta checksum matches");

    // پاکسازی فایل‌های موقت بعد از پایان تست
    remove(tempFile.c_str());
    fs::remove_all(".minigit");

    cout << "--- Tests Finished ---" << endl;
    return 0;
}