//
// Created by Nikan on 12/15/2026.
//
#include "../include/FileMetaData.h"
#include <string>

FileMeta :: FileMeta () {
    path = "";
    size = 0;
    checksum = "";
}

FileMeta::FileMeta(string filePath, long long fileSize, string fileChecksum) {

        path = filePath;
        size = fileSize;
        checksum = fileChecksum;

}

string FileMeta::getPath() const {
     return path;
}

string FileMeta::getChecksum() const {
    return checksum;
}

long long FileMeta::getSize() const {
    return size;
}

void FileMeta::setChecksum(string checksum) {
    this->checksum = checksum;
}

void FileMeta::setPath(string path) {
    this->path = path;
}

void FileMeta::setSize(long long size) {
    this->size = size;
}

bool FileMeta::operator==(const FileMeta &other) const {
    return (path == other.path && size == other.size && checksum == other.checksum);
}

