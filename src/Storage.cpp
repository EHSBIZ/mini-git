//
// Created by Nikan on 12/21/2026.
//
#include "../include/Storage.h"
#include "../include/FileSystemUtils.h"
#include "DeltaEngine.h"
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

    string currentBranch;
    bool detached = false;
    int headId = -1;
    int nextId = (commitId > 0) ? (commitId + 1) : 1;
    loadHead(currentBranch, detached, headId, nextId);
    if (commitId > 0 && nextId <= commitId) nextId = commitId + 1;

    Queue::Iterator it = files.getIterator();
    while (it.hasNext()) {
        FileMeta item = it.getCurrent();
        string srcPath = item.getPath();
        string destPath = objDir + "/" + srcPath;

        filesystem::path p(destPath);
        if (p.has_parent_path()) {
            createDirectory(p.parent_path().string());
        }

        // ۱. خواندن محتوای خام فایل (از دیسک یا در حالت merge از کامیت‌های قبلی)
        string newContent;
        bool hasContent = false;

        if (filesystem::is_regular_file(srcPath) && calculateChecksum(srcPath) == item.getChecksum()) {
            hasContent = readFileBytes(srcPath, newContent);
        }
        for (int sourceId = 1; sourceId < nextId && !hasContent; ++sourceId) {
            if (sourceId == commitId) continue;
            if (objectMatchesChecksum(sourceId, srcPath, item.getChecksum())) {
                int dummyDepth = 0;
                hasContent = readObjectContent(sourceId, srcPath, newContent, dummyDepth);
            }
        }
        if (!hasContent && filesystem::is_regular_file(srcPath)) {
            hasContent = readFileBytes(srcPath, newContent);
        }
        if (!hasContent) return false;

        string storedChecksum = item.getChecksum();
        if (storedChecksum.empty() && filesystem::is_regular_file(srcPath)) {
            storedChecksum = calculateChecksum(srcPath);
        }

        // ۲. تصمیم‌گیری بین ذخیره FULL یا DELTA
        string fullObj = "MINIGIT_FULL " + storedChecksum + "\n" + newContent;
        string toWrite = fullObj;

        if (commitId > 0) {
            int baseId = findParentWithFile(commitId, srcPath);
            if (baseId > 0) {
                string baseContent;
                int baseDepth = 0;
                if (readObjectContent(baseId, srcPath, baseContent, baseDepth) && baseDepth < MAX_DELTA_CHAIN) {
                    string deltaBody = DeltaEngine::computeDelta(baseContent, newContent);
                    string deltaObj = "MINIGIT_DELTA " + to_string(baseId) + " "
                                    + to_string(baseDepth + 1) + " " + storedChecksum + "\n"
                                    + deltaBody;
                    // فقط وقتی دلتا ذخیره می‌کنیم که واقعاً کم‌حجم‌تر از فایل کامل باشد
                    if (deltaObj.size() < fullObj.size()) {
                        toWrite = deltaObj;
                    }
                }
            }
        }

        if (!writeFileBytes(destPath, toWrite)) return false;
        it.next();
    }

    return true;
}

bool Storage::restoreCommitFiles(int commitId, const Queue& files) const {
    string currentBranch;
    bool detached = false;
    int headId = -1;
    int nextId = (commitId > 0) ? (commitId + 1) : 1;
    loadHead(currentBranch, detached, headId, nextId);
    int scanLimit = (commitId > 0 && commitId + 1 > nextId) ? (commitId + 1) : nextId;

    Queue::Iterator it = files.getIterator();
    while (it.hasNext()) {
        FileMeta item = it.getCurrent();
        string destPath = item.getPath();

        filesystem::path p(destPath);
        if (p.has_parent_path()) {
            createDirectory(p.parent_path().string());
        }

        bool found = false;
        int sourceCommitId = -1;

        if (objectMatchesChecksum(commitId, item.getPath(), item.getChecksum())) {
            found = true;
            sourceCommitId = commitId;
        }
        for (int sourceId = 1; !found && sourceId < scanLimit; ++sourceId) {
            if (objectMatchesChecksum(sourceId, item.getPath(), item.getChecksum())) {
                found = true;
                sourceCommitId = sourceId;
            }
        }
        if (!found) return false;

        string restoredContent;
        int dummyDepth = 0;
        if (!readObjectContent(sourceCommitId, item.getPath(), restoredContent, dummyDepth)) {
            return false;
        }
        if (!writeFileBytes(destPath, restoredContent)) return false;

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


bool Storage::readFileBytes(const string &filePath, string &outContent) {
    ifstream in(filePath, ios::binary);
    if (!in.is_open()) {
        return false;
    }

    outContent.clear();
    char ch;
    while (in.get(ch)) {
        outContent += ch;
    }

    return true;
}


bool Storage::writeFileBytes(const string &filePath, const string &content) {
    ofstream out(filePath, ios::binary);
    if (!out.is_open()) {
        return false;
    }

    for (size_t i = 0; i < content.size(); i++) {
        out.put(content[i]);
    }

    return out.good();
}


bool Storage::objectMatchesChecksum(int commitId, const string& relPath, const string& expectedChecksum) const {
    string objPath = repoDir + "/objects/" + to_string(commitId) + "/" + relPath;
    if (!filesystem::is_regular_file(objPath)) return false;

    ifstream in(objPath, ios::binary);
    if (!in.is_open()) return false;

    string header;
    getline(in, header, '\n');

    if (header.rfind("MINIGIT_FULL ", 0) == 0) {
        return header.substr(13) == expectedChecksum;
    }
    if (header.rfind("MINIGIT_DELTA ", 0) == 0) {
        istringstream hs(header.substr(14));
        int baseId = -1, depth = 0;
        string storedChecksum;
        if (hs >> baseId >> depth) {
            hs >> storedChecksum;
            return storedChecksum == expectedChecksum;
        }
        return false;
    }

    // matching with old files without header
    in.close();
    return calculateChecksum(objPath) == expectedChecksum;
}


int Storage::findParentWithFile(int commitId, const string& relPath) const {
    if (commitId <= 0) return -1;

    CommitNode startNode;
    Queue dummy;
    if (!loadCommitNode(commitId, startNode, dummy)) return -1;

    // جستجو روی زنجیره والد اصلی، و در صورت Merge بودن روی والد دوم
    int startParents[2] = { startNode.parentId, startNode.secondParentId };
    for (int p = 0; p < 2; p++) {
        int curr = startParents[p];
        int steps = 0;
        while (curr > 0 && steps < 4096) {
            steps++;
            string candidate = repoDir + "/objects/" + to_string(curr) + "/" + relPath;
            if (filesystem::is_regular_file(candidate)) {
                return curr;
            }
            CommitNode node;
            Queue ignored;
            if (!loadCommitNode(curr, node, ignored)) break;
            curr = node.parentId;
        }
    }
    return -1;
}

bool Storage::readObjectContent(int startCommitId, const string& relPath, string& outContent, int& outDepth) const {
    Stack<int> deltaStack;
    int currId = startCommitId;
    outDepth = 0;
    int steps = 0;

    // مرحله ۱: عقب‌گرد از کامیت هدف تا رسیدن به اولین فایل FULL
    while (steps < 4096) {
        steps++;

        string raw;
        string objPath = repoDir + "/objects/" + to_string(currId) + "/" + relPath;
        if (!readFileBytes(objPath, raw)) {
            return false;
        }

        // جدا کردن خط اول (هدر) از بقیه فایل (بدنه)
        size_t nl = raw.find('\n');
        string header = (nl == string::npos) ? raw : raw.substr(0, nl);
        string body   = (nl == string::npos) ? ""  : raw.substr(nl + 1);

        if (header.rfind("MINIGIT_FULL ", 0) == 0) {
            outContent = body;        // نسخه کامل پیدا شد!
            break;
        }
        else if (header.rfind("MINIGIT_DELTA ", 0) == 0) {
            istringstream hs(header.substr(14));
            int baseId = -1;
            if (!(hs >> baseId) || baseId <= 0 || baseId == currId) {
                return false;
            }
            deltaStack.push(currId);  // آیدی این دلتا را نگه دار تا بعداً اعمالش کنیم
            currId = baseId;          // یک پله برو عقب سراغ کامیت پایه
        }
        else {
            // حالت احتیاطی برای فایل‌های قدیمی بدون هدر
            outContent = raw;
            break;
        }
    }

    if (steps >= 4096) return false;

    // تعداد دلتاهایی که در راه برگشت جمع کردیم، دقیقاً همان عمق زنجیره است
    outDepth = deltaStack.size();

    // مرحله ۲: جلو رفتن و اعمال دلتاها به ترتیب از قدیمی به جدید
    while (!deltaStack.isEmpty()) {
        int deltaId = deltaStack.top();
        deltaStack.pop();

        string raw;
        string objPath = repoDir + "/objects/" + to_string(deltaId) + "/" + relPath;
        if (!readFileBytes(objPath, raw)) {
            return false;
        }

        size_t nl = raw.find('\n');
        if (nl == string::npos) return false;

        string deltaBody = raw.substr(nl + 1);
        string nextContent;
        if (!DeltaEngine::applyDelta(outContent, deltaBody, nextContent)) {
            return false;
        }
        outContent = nextContent;
    }

    return true;
}
