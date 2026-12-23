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

namespace {
    bool isAncestorDFS(CommitNode* current, const CommitNode* target, int depth = 0) {
        if (current == nullptr || target == nullptr || depth > 2048) return false;
        if (current->id == target->id) return true;
        if (current->parent != nullptr && isAncestorDFS(current->parent, target, depth + 1))
            return true;

        return false;
    }

    CommitNode* dfsFindLCA(CommitNode* curA, const CommitNode* rootB, int depth = 0) {
        if (curA == nullptr || rootB == nullptr || depth > 2048) return nullptr;

        const CommitNode* curB = rootB;
        int guardB = 0;

        while (curB != nullptr && guardB < 2048) {
            if (curA->id == curB->id) return curA;
            curB = curB->parent;
            ++guardB;
        }

        if (curA->parent != nullptr) {
            CommitNode* found = dfsFindLCA(curA->parent, rootB, depth + 1);
            if (found != nullptr) return found;
        }

        return nullptr;
    }
}

CommitNode* CommitList::restoreCommit(int id, const std::string& message, long long timestamp, int parentId) {
    if (CommitNode* existing = findCommitById(id))
        return existing;

    CommitNode* node = new CommitNode();
    node->id = id;
    node->message = message;
    node->timestamp = timestamp;
    node->parentId = parentId;
    node->parent = (parentId > 0) ? findCommitById(parentId) : nullptr;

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