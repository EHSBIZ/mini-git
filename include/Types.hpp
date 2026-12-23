#pragma once
#include <string>

struct FileEntry {
    std::string path;
    long long size = 0;
    std::string checksum;
};

struct CommitNode {
    int id = 0;
    int parentId = -1;
    long long timestamp = 0;
    std::string message;
    CommitNode *parent = nullptr;
    int secondParentId = -1;
    CommitNode* secondParent = nullptr;
};