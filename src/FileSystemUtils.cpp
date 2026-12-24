//
// Created by Nikan on 12/15/2026.
//
#include "../include/FileSystemUtils.h"
#include <filesystem> // creating directory
#include <cstdio>   // deleting file using remove()
#include <ctime> // time(0)
#include <fstream>
#include <cstdlib> // used for system function for making a file hidden
namespace fs = std::filesystem;

bool repoExists() {
    return fs::exists(".minigit") && fs::is_directory(".minigit");
}

bool createRepo() {
    if (repoExists()) {
        return false;
    }

    // creating .minigit
    bool created = fs::create_directory(".minigit");

    // make the file hidden
    if (created) {
        system("attrib +h .minigit");
    }

    return created;
}

bool fileExists(const string& path) {
    return fs::exists(path) && fs::is_regular_file(path);
}

long long getFileSize(const string& path) {
    if (!fileExists(path)) {
        return -1; // file not found
    }
    return fs::file_size(path);
}

string calculateChecksum(const string& filePath) {
    ifstream in(filePath, ios::binary);
    if (!in.is_open()) {
        return "";
    }

    unsigned long long hash = 0;
    char ch;
    while (in.get(ch)) {
        hash = hash * 31 + static_cast<unsigned char>(ch);
    }

    return to_string(hash);
}

FileMeta getFileMeta(const string& path) {
    if (!fileExists(path)) {
        return FileMeta();
    }

    long long size = getFileSize(path);
    string checksum = calculateChecksum(path);

    return FileMeta(path, size, checksum);
}


// creat a new directory (fine if already exist)
bool createDirectory(const string& path) {
    filesystem::create_directories(path);
    return true;
}

// copying a file char by char
// using ios::binary for better copying and avoid problems with \r and \n
bool copyFile(const string& srcPath, const string& destPath) {
    ifstream src(srcPath, ios::binary);
    ofstream dest(destPath, ios::binary);

    if (!src.is_open() || !dest.is_open()) {
        return false; // file cannot be opend
    }

    // copy work...
    char ch;
    while (src.get(ch)) {
        dest.put(ch);
    }

    return true;
}

// deleting a file    returns 0 if succeeds
bool deleteFile(const string& path) {
    return (remove(path.c_str()) == 0);
}

// creating a unique ID using time(0) and a counter
string generateUniqueId() {
    static int counter = 0;
    counter++;
    return to_string(time(0)) + "_" + to_string(counter);
}