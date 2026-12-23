#pragma once
#include "Types.hpp"
#include <string>

struct BranchNode {
    std::string name;
    CommitNode* head = nullptr;
    BranchNode* next = nullptr;
};

class CommitList {
private:
    CommitNode* allCommitsHead = nullptr; // سر لیست همه کامیت‌ها برای آزادسازی حافظه
    BranchNode* branchesHead = nullptr;   // سر لیست پیوندی شاخه‌ها
    std::string currentBranch = "master";
    CommitNode* detachedHead = nullptr;
    bool isDetached = false;
    int nextId = 1;

    BranchNode* findBranch(const std::string& name) const;

public:
    ~CommitList();

    CommitNode* createCommit(const std::string& message, long long timestamp);
    CommitNode* getHeadCommit() const;
    CommitNode* findCommitById(int id) const;
    bool checkoutCommit(int id);
    bool checkoutBranch(const std::string& branchName);
    void createBranch(const std::string& branchName);
    bool deleteBranch(const std::string& branchName);
    std::string getCurrentBranch() const;
    bool getIsDetached() const;
    CommitNode* getAllCommitsHead() const;
    BranchNode* getBranchesHead() const;
    CommitNode* restoreCommit(int id, const std::string& message, long long timestamp, int parentId, int secondParentId = -1);
    CommitNode* findCommonAncestorDFS(CommitNode* a, CommitNode* b) const;
    CommitNode* mergeBranch(const std::string& targetBranch, const std::string& message, long long timestamp);

    void setNextId(int id);
    int getNextId() const;
    bool setBranchHead(const std::string& branchName, int commitId);
};
