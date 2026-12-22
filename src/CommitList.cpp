#include "../include/CommitList.hpp"

struct CommitRegistryNode {
    CommitNode* commit = nullptr;
    CommitRegistryNode* next = nullptr;
};

namespace {
    CommitRegistryNode* registryHead = nullptr;

    void registerCommit(CommitNode* node) {
        CommitRegistryNode* entry = new CommitRegistryNode{node, registryHead};
        registryHead = entry;
    }

    void clearRegistry() {
        while (registryHead != nullptr) {
            CommitRegistryNode* next = registryHead->next;
            delete registryHead->commit;
            delete registryHead;
            registryHead = next;
        }
    }
}

CommitList::~CommitList() {
    clearRegistry();
    allCommitsHead = nullptr;

    while (branchesHead != nullptr) {
        BranchNode* next = branchesHead->next;
        delete branchesHead;
        branchesHead = next;
    }
}

BranchNode* CommitList::findBranch(const std::string& name) const {
    BranchNode* cur = branchesHead;

    while (cur != nullptr) {
        if (cur->name == name) 
            return cur;

        cur = cur->next;
    }

    return nullptr;
}

CommitNode* CommitList::createCommit(const std::string& message, long long timestamp) {
    CommitNode* prevHead = getHeadCommit();

    CommitNode* node = new CommitNode();
    node->id = nextId++;
    node->parentId = (prevHead != nullptr) ? prevHead->id : -1;
    node->timestamp = timestamp;
    node->message = message;
    node->parent = prevHead;

    registerCommit(node);
    allCommitsHead = node;

    BranchNode* active = findBranch(currentBranch);
    if (active == nullptr) {
        BranchNode* newBranch = new BranchNode{currentBranch, node, branchesHead};
        branchesHead = newBranch;
        isDetached = false;
        detachedHead = nullptr;
    } 
    
    else if (isDetached) 
        detachedHead = node;

    else 
        active->head = node;

    return node;
}

CommitNode* CommitList::getHeadCommit() const {
    if (isDetached)
        return detachedHead;
    
    BranchNode* active = findBranch(currentBranch);
    return (active != nullptr) ? active->head : nullptr;
}

CommitNode* CommitList::findCommitById(int id) const {
    CommitRegistryNode* cur = registryHead;
    while (cur != nullptr) {
        if (cur->commit != nullptr && cur->commit->id == id)
            return cur->commit;
        
        cur = cur->next;
    }
    return nullptr;
}

bool CommitList::checkoutCommit(int id) {
    CommitNode* target = findCommitById(id);
    if (target == nullptr)
        return false;
    
    isDetached = true;
    detachedHead = target;
    return true;
}

bool CommitList::checkoutBranch(const std::string& branchName) {
    BranchNode* target = findBranch(branchName);
    if (target == nullptr)
        return false;
    
    currentBranch = branchName;
    isDetached = false;
    detachedHead = nullptr;
    return true;
}

void CommitList::createBranch(const std::string& branchName) {
    if (findBranch(branchName) != nullptr) 
        return;

    BranchNode* newBranch = new BranchNode{branchName, getHeadCommit(), branchesHead};
    branchesHead = newBranch;
}

std::string CommitList::getCurrentBranch() const {
    return currentBranch;
}

bool CommitList::getIsDetached() const {
    return isDetached;
}

CommitNode* CommitList::getAllCommitsHead() const {
    return allCommitsHead;
}

BranchNode* CommitList::getBranchesHead() const {
    return branchesHead;
}