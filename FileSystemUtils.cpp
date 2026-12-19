//
// Created by Nikan on 12/15/2026.
//
#include "FileSystemUtils.h"
#include <filesystem>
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

string calculateChecksum(const string& path) {
    FILE* file = fopen(path.c_str(), "rb");
    if (file == nullptr) {
        return "";
    }

    long long sum = 0;
    int ch;

    while ((ch = fgetc(file)) != EOF) {
        sum += ch;
    }

    fclose(file);
    return to_string(sum);
}

FileMeta getFileMeta(const string& path) {
    if (!fileExists(path)) {
        return FileMeta();
    }

    long long size = getFileSize(path);
    string checksum = calculateChecksum(path);

    return FileMeta(path, size, checksum);
}