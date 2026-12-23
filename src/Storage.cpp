//
// Created by Nikan on 12/21/2026.
//
#include "../include/Storage.h"
#include "../include/FileSystemUtils.h"
#include <filesystem>

Storage::Storage(const string& repositoryDir) {
    repoDir = repositoryDir;
}

bool Storage::initStorage() const {
    createDirectory(repoDir);
    createDirectory(repoDir + "/commits");
    createDirectory(repoDir + "/objects");
    return true;
}

// ==========================================
// reading a writing a Queue
// ==========================================

void Storage::writeQueue(ofstream& out, const Queue& q) const {
    out << q.size() << "\n";

    Queue::Iterator it = q.getIterator();
    while (it.hasNext()) {
        FileMeta item = it.getCurrent();
        out << item.getPath() << "\n";
        out << item.getSize() << "\n";
        out << item.getChecksum() << "\n";
        it.next();
    }
}

bool Storage::readQueue(ifstream& in, Queue& q) const {
    q.clear();

    int count;
    if (!(in >> count)) {
        return false;
    }
    in.ignore(); // ignoring \n after reading -count-

    for (int i = 0; i < count; i++) {
        string path, checksum;
        long long fileSize;

        getline(in, path);
        in >> fileSize;
        in.ignore(); // ignoring \n after reading -fileSize-
        getline(in, checksum);

        q.push(FileMeta(path, fileSize, checksum));
    }

    return true;
}

// ==========================================
// saving and writing Queue
// ==========================================

bool Storage::saveQueue(const Queue& q, const string& fileName) const {
    createDirectory(repoDir);
    ofstream out(repoDir + "/" + fileName);
    if (!out.is_open()) {
        return false;
    }

    writeQueue(out, q);
    return true;
}

bool Storage::loadQueue(Queue& q, const string& fileName) const {
    q.clear();
    ifstream in(repoDir + "/" + fileName);
    if (!in.is_open()) {
        return false;
    }

    return readQueue(in, q);
}

// ==========================================
// saving and writing Stack<string>  (Undo Stack)
// ==========================================

bool Storage::saveStringStack(const Stack<string>& s, const string& fileName) const {
    createDirectory(repoDir);
    ofstream out(repoDir + "/" + fileName);
    if (!out.is_open()) {
        return false;
    }

    // reversing stack --> will be written from bottom to top in file
    Stack<string> copy = s;
    Stack<string> reversed;
    while (!copy.isEmpty()) {
        reversed.push(copy.top());
        copy.pop();
    }

    out << reversed.size() << "\n";
    while (!reversed.isEmpty()) {
        out << reversed.top() << "\n";
        reversed.pop();
    }

    return true;
}

bool Storage::loadStringStack(Stack<string>& s, const string& fileName) const {
    s.clear();
    ifstream in(repoDir + "/" + fileName);
    if (!in.is_open()) {
        return false;
    }

    int count;
    if (!(in >> count)) {
        return false;
    }
    in.ignore();

    for (int i = 0; i < count; i++) {
        string line;
        getline(in, line);
        s.push(line);
    }

    return true;
}

// ==========================================
// saving and loading Stack<Queue> (Stash)
// ==========================================

bool Storage::saveQueueStack(const Stack<Queue>& s, const string& fileName) const {
    createDirectory(repoDir);
    ofstream out(repoDir + "/" + fileName);
    if (!out.is_open()) {
        return false;
    }

    Stack<Queue> copy = s;
    Stack<Queue> reversed;
    while (!copy.isEmpty()) {
        reversed.push(copy.top());
        copy.pop();
    }

    out << reversed.size() << "\n";
    while (!reversed.isEmpty()) {
        writeQueue(out, reversed.top());
        reversed.pop();
    }

    return true;
}

bool Storage::loadQueueStack(Stack<Queue>& s, const string& fileName) const {
    s.clear();
    ifstream in(repoDir + "/" + fileName);
    if (!in.is_open()) {
        return false;
    }

    int count;
    if (!(in >> count)) {
        return false;
    }
    in.ignore();

    for (int i = 0; i < count; i++) {
        Queue q;
        if (!readQueue(in, q)) {
            return false;
        }
        s.push(q);
    }

    return true;
}



// ==========================================
// 4. saving and loading CommitNode using ID
// ==========================================

bool Storage::saveCommitNode(const CommitNode& node, const Queue& files) const {
    string commitsDir = repoDir + "/commits";
    createDirectory(commitsDir);

    string filePath = commitsDir + "/commit_" + to_string(node.id) + ".txt";
    ofstream out(filePath);
    if (!out.is_open()) {
        return false;
    }

    out << "MINIGIT_COMMIT_V2\n";
    out << node.id << "\n";
    out << node.parentId << "\n";
    out << node.secondParentId << "\n";
    out << node.timestamp << "\n";
    out << node.message << "\n";
    writeQueue(out, files); // saving commit files

    return true;
}

bool Storage::loadCommitNode(int commitId, CommitNode& outNode, Queue& outFiles) const {
    outFiles.clear();

    string filePath = repoDir + "/commits/commit_" + to_string(commitId) + ".txt";
    ifstream in(filePath);
    if (!in.is_open()) {
        return false;
    }

    string firstLine;
    if (!getline(in, firstLine)) return false;
    if (firstLine == "MINIGIT_COMMIT_V2") {
        if (!(in >> outNode.id >> outNode.parentId >> outNode.secondParentId >> outNode.timestamp)) return false;
        in.ignore();
    } else {
        try { outNode.id = stoi(firstLine); } catch (...) { return false; }
        outNode.secondParentId = -1;
        if (!(in >> outNode.parentId >> outNode.timestamp)) return false;
        in.ignore();
    }
    getline(in, outNode.message);

    outNode.parent = nullptr; // address will be defined later in CommitList

    return readQueue(in, outFiles);
}

// ==========================================
//saving and loading commit files
// ==========================================

bool Storage::saveCommitFiles(int commitId, const Queue& files) const {
    string objDir = repoDir + "/objects/" + to_string(commitId);
    filesystem::remove_all(objDir);
    createDirectory(objDir);

    Queue::Iterator it = files.getIterator();
    while (it.hasNext()) {
        FileMeta item = it.getCurrent();
        string srcPath = item.getPath();
        string destPath = objDir + "/" + srcPath;

        // اگر فایل داخل زیرپوشه بود، اول پوشه والدش را در مقصد می‌سازیم
        filesystem::path p(destPath);
        if (p.has_parent_path()) {
            createDirectory(p.parent_path().string());
        }

        bool copied = false;
        string currentBranch;
        bool detached = false;
        int headId = -1, nextId = 1;
        loadHead(currentBranch, detached, headId, nextId);
        if (filesystem::is_regular_file(srcPath) && calculateChecksum(srcPath) == item.getChecksum())
            copied = copyFile(srcPath, destPath);
        for (int sourceId = 1; sourceId < nextId && !copied; ++sourceId) {
            string candidate = repoDir + "/objects/" + to_string(sourceId) + "/" + srcPath;
            if (filesystem::is_regular_file(candidate) && calculateChecksum(candidate) == item.getChecksum())
                copied = copyFile(candidate, destPath);
        }
        if (!copied && filesystem::is_regular_file(srcPath)) copied = copyFile(srcPath, destPath);
        if (!copied) return false;
        it.next();
    }

    return true;
}

bool Storage::restoreCommitFiles(int commitId, const Queue& files) const {
    string currentBranch;
    bool detached = false;
    int headId = -1, nextId = commitId + 1;
    loadHead(currentBranch, detached, headId, nextId);

    Queue::Iterator it = files.getIterator();
    while (it.hasNext()) {
        FileMeta item = it.getCurrent();
        string destPath = item.getPath();

        filesystem::path p(destPath);
        if (p.has_parent_path()) {
            createDirectory(p.parent_path().string());
        }

        string sourcePath;
        string preferred = repoDir + "/objects/" + to_string(commitId) + "/" + item.getPath();
        if (filesystem::is_regular_file(preferred) && calculateChecksum(preferred) == item.getChecksum()) sourcePath = preferred;
        for (int sourceId = 1; sourcePath.empty() && sourceId < nextId; ++sourceId) {
            string candidate = repoDir + "/objects/" + to_string(sourceId) + "/" + item.getPath();
            if (filesystem::is_regular_file(candidate) && calculateChecksum(candidate) == item.getChecksum()) sourcePath = candidate;
        }
        if (sourcePath.empty() || !copyFile(sourcePath, destPath)) return false;
        it.next();
    }

    return true;
}

// ==========================================
// 6. saving and restoring -head- and -nextId-
// ==========================================

bool Storage::saveHead(const string& currentBranch, bool isDetached, int headCommitId, int nextId) const {
    createDirectory(repoDir);
    ofstream out(repoDir + "/HEAD.txt");
    if (!out.is_open()) {
        return false;
    }

    out << currentBranch << "\n";
    out << (isDetached ? 1 : 0) << "\n";
    out << headCommitId << "\n";
    out << nextId << "\n";

    return true;
}

bool Storage::loadHead(string& currentBranch, bool& isDetached, int& headCommitId, int& nextId) const {
    ifstream in(repoDir + "/HEAD.txt");
    if (!in.is_open()) {
        return false;
    }

    if (!getline(in, currentBranch)) {
        return false;
    }

    int detachedInt;
    if (!(in >> detachedInt >> headCommitId >> nextId)) {
        return false;
    }

    isDetached = (detachedInt == 1);
    return true;
}

// ==========================================
// saving and loading Branches
// ==========================================

bool Storage::saveBranches(const Stack<BranchData>& branches, const string& fileName) const {
    createDirectory(repoDir);
    ofstream out(repoDir + "/" + fileName);
    if (!out.is_open()) {
        return false;
    }

    // reversing -copy- to be in correct order in file
    Stack<BranchData> copy = branches;
    Stack<BranchData> reversed;
    while (!copy.isEmpty()) {
        reversed.push(copy.top());
        copy.pop();
    }

    out << reversed.size() << "\n";
    while (!reversed.isEmpty()) {
        BranchData b = reversed.top();
        out << b.name << "\n";
        out << b.headCommitId << "\n";
        reversed.pop();
    }

    return true;
}

bool Storage::loadBranches(Stack<BranchData>& branches, const string& fileName) const {
    branches.clear();
    ifstream in(repoDir + "/" + fileName);
    if (!in.is_open()) {
        return false;
    }

    int count;
    if (!(in >> count)) {
        return false;
    }
    in.ignore();

    for (int i = 0; i < count; i++) {
        string name;
        int headId;

        getline(in, name);
        in >> headId;
        in.ignore();

        branches.push(BranchData(name, headId));
    }

    return true;
}

// ==========================================
// check for commits and deleting it
// ==========================================

bool Storage::commitExists(int commitId) const {
    string filePath = repoDir + "/commits/commit_" + to_string(commitId) + ".txt";
    ifstream in(filePath);
    return in.is_open();
}

bool Storage::deleteCommit(int commitId) const {
    string commitFile = repoDir + "/commits/commit_" + to_string(commitId) + ".txt";
    string objDir = repoDir + "/objects/" + to_string(commitId);

    bool removedFile = deleteFile(commitFile);
    filesystem::remove_all(objDir); // Deleting the folder containing the files from that commit

    return removedFile;
}


//================================================
// Garbage collecting phase (gc)
//================================================

void Storage::markReachableFrom(int startCommitId, bool *reachable, int maxId) const {
    Stack<int> pending;
    pending.push(startCommitId);
    while (!pending.isEmpty()) {
        int id = pending.top(); pending.pop();
        if (id <= 0 || id > maxId || reachable[id]) continue;
        CommitNode node;
        Queue ignored;
        if (!loadCommitNode(id, node, ignored)) continue;
        reachable[id] = true;
        pending.push(node.parentId);
        pending.push(node.secondParentId);
    }
}

int Storage::runGarbageCollection() const {
    string currentBranch;
    bool isDetached = false;
    int headCommitId = -1;
    int nextId = 1;

    // no need to gc if -Head- dose not exists or no commits has been found
    if (!loadHead(currentBranch, isDetached, headCommitId, nextId)) {
        return 0;
    }

    int maxId = nextId - 1;
    if (maxId <= 0) {
        return 0;
    }

    // empty parentheses () automatically initialize all array elements to false.
    bool* reachable = new bool[maxId + 1]();


    // ******* Mark phase 1: (marking active commits) *******

    // 1. begins from HeadCommits
    Stack<BranchData> branches;
    if (loadBranches(branches)) {
        while (!branches.isEmpty()) {
            BranchData branch = branches.top();
            branches.pop();
            markReachableFrom(branch.headCommitId, reachable, maxId);
        }
    }

    // 2.begins from  HEAD (necessary to protect commits in the state Detached HEAD)
    markReachableFrom(headCommitId, reachable, maxId);

    // ******* phase 2: Sweep (deleting orphan commits) *******
    int deletedCount = 0;
    for (int id = 1; id <= maxId; id++) {
        // checking !reachable[id] first, no need to access files for active commits
        if (!reachable[id] && commitExists(id)) {
            if (deleteCommit(id)) {
                deletedCount++;
            }
        }
    }

    delete[] reachable;
    return deletedCount;
}
