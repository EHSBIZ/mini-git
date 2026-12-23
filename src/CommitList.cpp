#include "../include/CommitList.hpp"
#include "../include/Queue.h"
#include "../include/Stack.h"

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

bool CommitList::deleteBranch(const std::string& branchName) {
    if (branchName == currentBranch) return false;
    BranchNode* previous = nullptr;
    BranchNode* current = branchesHead;
    while (current != nullptr && current->name != branchName) {
        previous = current;
        current = current->next;
    }
    if (current == nullptr) return false;
    if (previous == nullptr) branchesHead = current->next;
    else previous->next = current->next;
    delete current;
    return true;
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

namespace {
    std::string visitedKey(int id) { return "commit:" + std::to_string(id); }

    bool isAncestorDFS(CommitNode* current, const CommitNode* target) {
        if (current == nullptr || target == nullptr) return false;
        Stack<CommitNode*> pending;
        Queue visited;
        pending.push(current);
        while (!pending.isEmpty()) {
            CommitNode* node = pending.top(); pending.pop();
            if (node == nullptr) continue;
            if (node->id == target->id) return true;
            std::string key = visitedKey(node->id);
            if (visited.contains(key)) continue;
            visited.push(FileMeta(key, 0, ""));
            if (node->secondParent != nullptr) pending.push(node->secondParent);
            if (node->parent != nullptr) pending.push(node->parent);
        }
        return false;
    }

    CommitNode* dfsFindLCA(CommitNode* rootA, const CommitNode* rootB) {
        if (rootA == nullptr || rootB == nullptr) return nullptr;
        Stack<CommitNode*> pending;
        Queue visited;
        pending.push(rootA);
        while (!pending.isEmpty()) {
            CommitNode* node = pending.top(); pending.pop();
            if (node == nullptr) continue;
            std::string key = visitedKey(node->id);
            if (visited.contains(key)) continue;
            visited.push(FileMeta(key, 0, ""));
            if (isAncestorDFS(const_cast<CommitNode*>(rootB), node)) return node;
            if (node->secondParent != nullptr) pending.push(node->secondParent);
            if (node->parent != nullptr) pending.push(node->parent);
        }
        return nullptr;
    }
}

CommitNode* CommitList::restoreCommit(int id, const std::string& message, long long timestamp, int parentId, int secondParentId) {
    if (CommitNode* existing = findCommitById(id))
        return existing;

    CommitNode* node = new CommitNode();
    node->id = id;
    node->message = message;
    node->timestamp = timestamp;
    node->parentId = parentId;
    node->parent = (parentId > 0) ? findCommitById(parentId) : nullptr;
    node->secondParentId = secondParentId;
    node->secondParent = (secondParentId > 0) ? findCommitById(secondParentId) : nullptr;

    registerCommit(node);
    allCommitsHead = node;

    if (id >= nextId)
        nextId = id + 1;

    return node;
}

CommitNode* CommitList::findCommonAncestorDFS(CommitNode* a, CommitNode* b) const {
    if (a == nullptr || b == nullptr) return nullptr;
    if (isAncestorDFS(a, b)) return b;
    if (isAncestorDFS(b, a)) return a;
    return dfsFindLCA(a, b);
}

CommitNode* CommitList::mergeBranch(const std::string& targetBranch, const std::string& message, long long timestamp) {
    BranchNode* target = findBranch(targetBranch);
    if (target == nullptr || target->head == nullptr) return nullptr;

    CommitNode* currentHead = getHeadCommit();
    if (currentHead == nullptr) return nullptr;

    if (currentHead->id == target->head->id)
        return currentHead;

    if (isAncestorDFS(currentHead, target->head)) return currentHead;
    if (isAncestorDFS(target->head, currentHead)) {
        if (!isDetached) {
            BranchNode* active = findBranch(currentBranch);
            if (active != nullptr) active->head = target->head;
        } else detachedHead = target->head;
        return target->head;
    }

    CommitNode* lca = findCommonAncestorDFS(currentHead, target->head);
    (void)lca; // برای شفافیت مسیر DAG/DFS در ادغام

    CommitNode* merged = createCommit(message, timestamp);
    if (merged != nullptr) {
        merged->parentId = currentHead->id;
        merged->parent = currentHead;
        merged->secondParentId = target->head->id;
        merged->secondParent = target->head;
    }

    return merged;
}

void CommitList::setNextId(int id) {
    if (id > nextId)
        nextId = id;
}

int CommitList::getNextId() const { return nextId; }

bool CommitList::setBranchHead(const std::string& branchName, int commitId) {
    BranchNode* branch = findBranch(branchName);
    if (branch == nullptr) 
        return false;
    
    if (commitId <= 0) {
        branch->head = nullptr;
        return true;
    }

    CommitNode* node = findCommitById(commitId);
    if (node == nullptr) 
        return false;
    
    branch->head = node;
    return true;
}
