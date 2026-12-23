#include "../include/Cli.hpp"
#include "../include/FileSystemUtils.h"
#include <iostream>
#include <filesystem>
#include <ctime>
#include <cstddef>

using namespace std;
namespace fs = filesystem;

bool Cli::repoExists() const {
    return ::repoExists();
}

void Cli::printUsage() const {
    cout << "Usage:\n"
         << "  minigit init\n"
         << "  minigit add <filename>\n"
         << "  minigit status\n"
         << "  minigit commit <message>\n"
         << "  minigit branch [name | --sort]\n"
         << "  minigit checkout <branch|id>\n"
         << "  minigit log [--date-order]\n"
         << "  minigit ls-files [--sort=size]\n"
         << "  minigit undo\n"
         << "  minigit stash [push|pop]\n"
         << "  minigit gc\n"
         << "  minigit merge <branch>\n";
}

void Cli::loadState() {
    ignoreManager.loadFromFile(".minigitignore");
    storage.loadQueue(stagingQueue, "staging.txt");
    storage.loadStringStack(undoStack, "undo.txt");
    storage.loadQueueStack(stashStack, "stash.txt");

    string branch = "master";
    bool detached = false;
    int headId = -1;
    int nextId = 1;

    if (!storage.loadHead(branch, detached, headId, nextId))
        return;

    Stack<BranchData> branches;
    bool hasBranches = storage.loadBranches(branches, "branches.txt");

    // 1) ساخت همه شاخه‌ها و نگه داشتن لیست موقت برای ست کردن head بعد از restore
    Stack<BranchData> branchesCopy;

    if (hasBranches) {
        while (!branches.isEmpty()) {
            BranchData b = branches.top();
            branches.pop();

            if (!b.name.empty()) {
                commitList.createBranch(b.name);
                branchesCopy.push(b);
            }
        }
    }

    // 2) بازسازی زنجیره کامیت‌ها از headId و از head هر شاخه
    auto restoreChainFrom = [&](int startId) {
        int curId = startId;
        int guard = 0;

        while (curId > 0 && guard < 1024) {
            CommitNode node;
            Queue files;

            if (!storage.loadCommitNode(curId, node, files))
                break;

            commitList.restoreCommit(node.id, node.message, node.timestamp, node.parentId);
            curId = node.parentId;
            ++guard;
        }
    };

    restoreChainFrom(headId);

    Stack<BranchData> branchesRestore = branchesCopy;
    while (!branchesRestore.isEmpty()) {
        BranchData b = branchesRestore.top();
        branchesRestore.pop();

        if (b.headCommitId > 0)
            restoreChainFrom(b.headCommitId);
    }

    // 3) اتصال head هر شاخه به گره بازسازی‌شده
    while (!branchesCopy.isEmpty()) {
        BranchData b = branchesCopy.top();
        branchesCopy.pop();

        if (!b.name.empty() && b.headCommitId > 0)
            commitList.setBranchHead(b.name, b.headCommitId);
    }

    // 4) تنظیم nextId طوری که ID تکراری ساخته نشود
    int maxId = (headId > 0) ? headId : 0;
    CommitNode* reg = commitList.getAllCommitsHead();

    while (reg != nullptr) {
        if (reg->id > maxId) maxId = reg->id;
        reg = reg->parent;
    }

    int candidateNext = (nextId > maxId + 1) ? nextId : (maxId + 1);
    commitList.setNextId(candidateNext);

    // 5) تنظیم وضعیت نهایی HEAD
    if (!detached)
        commitList.checkoutBranch(branch);
    else if (headId > 0)
        commitList.checkoutCommit(headId);
}

void Cli::saveState() const {
    storage.saveQueue(stagingQueue, "staging.txt");
    storage.saveStringStack(undoStack, "undo.txt");
    storage.saveQueueStack(stashStack, "stash.txt");

    CommitNode* head = commitList.getHeadCommit();
    int headId = (head != nullptr) ? head->id : -1;
    int nextId = (head != nullptr) ? (head->id + 1) : 1;

    Stack<BranchData> branches;
    BranchNode* cur = commitList.getBranchesHead();

    while (cur != nullptr) {
        int bHeadId = (cur->head != nullptr) ? cur->head->id : -1;
        branches.push(BranchData(cur->name, bHeadId));
        cur = cur->next;
    }

    storage.saveBranches(branches, "branches.txt");
    storage.saveHead(commitList.getCurrentBranch(), commitList.getIsDetached(), headId, nextId);
}

int Cli::handleInit() {
    if (repoExists()) {
        cout << "Warning: Repository already initialized (.minigit exists).\n";
        return 0;
    }

    if (!createRepo() || !storage.initStorage()) {
        cerr << "Error: Failed to initialize .minigit repository.\n";
        return 1;
    }

    saveState();
    cout << "Initialized empty Mini-Git repository in .minigit/\n";
    return 0;
}

int Cli::handleAdd(const string& filename) {
    if (filename.empty()) {
        cerr << "Error: Missing filename for 'add'.\n";
        return 1;
    }

    if (!fileExists(filename)) {
        cerr << "Error: File '" << filename << "' does not exist.\n";
        return 1;
    }

    if (ignoreManager.isIgnored(filename)) {
        cout << "Ignored by .minigitignore: " << filename << "\n";
        return 0;
    }

    FileMeta meta = getFileMeta(filename);
    stagingQueue.updateOrPush(meta);
    undoStack.push(filename);
    saveState();

    cout << "[Staged] " << filename << "\n";
    return 0;
}

int Cli::handleStatus() {
    cout << "Branch: " << commitList.getCurrentBranch()
         << (commitList.getIsDetached() ? " (detached)" : "") << "\n";
    cout << "Staged files (" << stagingQueue.size() << "):\n";

    Queue::Iterator it = stagingQueue.getIterator();
    while (it.hasNext()) {
        FileMeta item = it.getCurrent();
        cout << "  - " << item.getPath() << " (" << item.getSize() << " bytes)\n";
        it.next();
    }

    return 0;
}

int Cli::handleCommit(const string& message) {
    if (stagingQueue.empty()) {
        cerr << "Error: Nothing staged to commit.\n";
        return 1;
    }

    CommitNode* node = commitList.createCommit(message, static_cast<long long>(time(nullptr)));
    if (node == nullptr) {
        cerr << "Error: Failed to create commit node.\n";
        return 1;
    }

    storage.saveCommitNode(*node, stagingQueue);
    storage.saveCommitFiles(node->id, stagingQueue);

    stagingQueue.clear();

    while (!undoStack.isEmpty()) {
        undoStack.pop();
    }

    saveState();

    cout << "[Commit #" << node->id << "] " << node->message
         << " (parent: " << node->parentId << ")\n";
    return 0;
}

int Cli::handleBranch(const string& name, bool sortAlpha) {
    if (!name.empty()) {
        commitList.createBranch(name);
        saveState();
        cout << "Branch '" << name << "' created.\n";
        return 0;
    }

    size_t count = 0;
    BranchNode* cur = commitList.getBranchesHead();

    while (cur != nullptr) {
        ++count;
        cur = cur->next;
    }

    if (count == 0)
        return 0;

    string* names = new string[count];
    cur = commitList.getBranchesHead();

    for (size_t i = 0; i < count; ++i) {
        names[i] = cur->name;
        cur = cur->next;
    }

    if (sortAlpha)
        Sorting::sortBranchesAlpha(names, count);

    string active = commitList.getCurrentBranch();

    for (size_t i = 0; i < count; ++i)
        cout << (names[i] == active ? "* " : "  ") << names[i] << "\n";

    delete[] names;
    return 0;
}

int Cli::handleCheckout(const string& target) {
    bool isNumber = !target.empty();

    for (char c : target) {
        if (c < '0' || c > '9') {
            isNumber = false;
            break;
        }
    }

    if (isNumber) {
        int id = stoi(target);
        CommitNode outNode;
        Queue outFiles;

        if (!storage.loadCommitNode(id, outNode, outFiles)) {
            cerr << "Error: Commit #" << id << " not found.\n";
            return 1;
        }

        storage.restoreCommitFiles(id, outFiles);
        commitList.checkoutCommit(id);
        saveState();
        cout << "HEAD detached at commit #" << id << ".\n";
        return 0;
    }

    if (!commitList.checkoutBranch(target)) {
        cerr << "Error: Branch '" << target << "' not found.\n";
        return 1;
    }

    CommitNode* head = commitList.getHeadCommit();
    if (head != nullptr) {
        CommitNode outNode;
        Queue outFiles;

        if (storage.loadCommitNode(head->id, outNode, outFiles))
            storage.restoreCommitFiles(head->id, outFiles);
    }

    saveState();
    cout << "Switched to branch '" << target << "'.\n";
    return 0;
}

int Cli::handleLog(bool dateOrder) {
    CommitNode* head = commitList.getHeadCommit();

    if (head == nullptr) {
        cout << "No commits yet.\n";
        return 0;
    }

    const size_t capacity = 256;
    CommitNode** commits = new CommitNode*[capacity];
    size_t count = 0;

    int currentId = head->id;

    while (currentId > 0 && count < capacity) {
        CommitNode* node = new CommitNode();
        Queue files;

        if (!storage.loadCommitNode(currentId, *node, files)) {
            delete node;
            break;
        }

        if (CommitNode* memNode = commitList.findCommitById(node->id)) {
            node->secondParent = memNode->secondParent;
        }

        commits[count++] = node;
        currentId = node->parentId;
    }

    if (dateOrder && count > 1)
        Sorting::sortCommitsByTime(commits, count, true);

    for (size_t i = 0; i < count; ++i) {
        cout << "commit #" << commits[i]->id
             << " (parent: " << commits[i]->parentId << ")";
        if (commits[i]->secondParent != nullptr) {
            cout << " (merge: " << commits[i]->secondParent->id << ")";
        }
        cout << " [" << commits[i]->timestamp << "] "
             << commits[i]->message << "\n";
    }

    for (size_t i = 0; i < count; ++i)
        delete commits[i];

    delete[] commits;
    return 0;
}

int Cli::handleLsFiles(bool sortBySize) {
    size_t count = stagingQueue.size();

    if (count == 0) {
        cout << "No staged files.\n";
        return 0;
    }

    FileMeta* files = new FileMeta[count];
    Queue::Iterator it = stagingQueue.getIterator();
    size_t idx = 0;

    while (it.hasNext() && idx < count) {
        files[idx++] = it.getCurrent();
        it.next();
    }

    if (sortBySize && count > 1)
        Sorting::sortFilesBySize(files, count, false);

    for (size_t i = 0; i < count; ++i)
        cout << files[i].getPath() << " (" << files[i].getSize() << " bytes)\n";

    delete[] files;
    return 0;
}

int Cli::handleUndo() {
    if (undoStack.isEmpty()) {
        cout << "Nothing to undo.\n";
        return 0;
    }

    string lastFile = undoStack.top();
    undoStack.pop();
    stagingQueue.popBack();
    saveState();
    cout << "Unstaged: " << lastFile << "\n";
    return 0;
}

int Cli::handleStash(const string& subcmd) {
    if (subcmd == "pop") {
        if (stashStack.isEmpty()) {
            cout << "Stash is empty.\n";
            return 0;
        }

        stagingQueue = stashStack.top();
        stashStack.pop();
        saveState();
        cout << "Popped stash (" << stagingQueue.size() << " files).\n";
        return 0;
    }

    if (stagingQueue.empty()) {
        cout << "Nothing to stash.\n";
        return 0;
    }

    stashStack.push(stagingQueue);
    stagingQueue.clear();
    saveState();
    cout << "Stashed changes.\n";
    return 0;
}

int Cli::handleGc() {
    int deleted = storage.runGarbageCollection();
    cout << "Garbage collection removed " << deleted << " orphan commit(s).\n";
    return 0;
}

int Cli::run(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage();
        return 1;
    }

    string command = argv[1];

    if (command == "init")
        return handleInit();

    if (!repoExists()) {
        cerr << "Error: Not a minigit repository. Run 'minigit init' first.\n";
        return 1;
    }

    loadState();

    if (command == "add") {
        if (argc < 3) {
            cerr << "Error: Usage 'minigit add <filename>'.\n";
            return 1;
        }

        return handleAdd(argv[2]);
    }

    if (command == "status")
        return handleStatus();

    if (command == "commit") {
        if (argc < 3) {
            cerr << "Error: Usage 'minigit commit <message>'.\n";
            return 1;
        }

        return handleCommit(argv[2]);
    }

    if (command == "branch") {
        if (argc >= 3 && string(argv[2]) == "--sort")
            return handleBranch("", true);

        string name = (argc >= 3) ? argv[2] : "";
        return handleBranch(name, true);
    }

    if (command == "checkout") {
        if (argc < 3) {
            cerr << "Error: Usage 'minigit checkout <branch|id>'.\n";
            return 1;
        }

        return handleCheckout(argv[2]);
    }

    if (command == "log") {
        bool dateOrder = (argc < 3) || (string(argv[2]) == "--date-order");
        return handleLog(dateOrder);
    }

    if (command == "ls-files") {
        bool sortBySize = (argc >= 3) && (string(argv[2]) == "--sort=size");
        return handleLsFiles(sortBySize);
    }

    if (command == "undo")
        return handleUndo();

    if (command == "stash") {
        string sub = (argc >= 3) ? argv[2] : "push";
        return handleStash(sub);
    }

    if (command == "merge") {
        if (argc < 3) {
            cerr << "Error: Usage 'minigit merge <branch>'.\n";
            return 1;
        }
        return handleMerge(argv[2]);
    }

    if (command == "gc")
        return handleGc();

    cerr << "Error: Unknown command '" << command << "'.\n";
    printUsage();
    return 1;
}

int Cli::handleMerge(const string& branchName) {
    if (branchName.empty()) {
        cerr << "Error: Missing branch name for 'merge'.\n";
        return 1;
    }

    if (branchName == commitList.getCurrentBranch()) {
        cout << "Already up to date.\n";
        return 0;
    }

    CommitNode* before = commitList.getHeadCommit();
    string msg = "Merge branch '" + branchName + "' into " + commitList.getCurrentBranch();
    CommitNode* merged = commitList.mergeBranch(branchName, msg, static_cast<long long>(time(nullptr)));

    if (merged == nullptr) {
        cerr << "Error: Cannot merge branch '" << branchName << "'.\n";
        return 1;
    }

    if (before != nullptr && merged->id == before->id) {
        cout << "Already up to date.\n";
        return 0;
    }

    Queue mergedFiles = stagingQueue;
    if (mergedFiles.empty()) {
        CommitNode tmpNode;
        Queue targetFiles;
        int targetId = (merged->secondParent != nullptr) ? merged->secondParent->id : -1;
        if (targetId > 0 && storage.loadCommitNode(targetId, tmpNode, targetFiles)) {
            Queue::Iterator it = targetFiles.getIterator();
            while (it.hasNext()) {
                mergedFiles.updateOrPush(it.getCurrent());
                it.next();
            }
        }
    }

    storage.saveCommitNode(*merged, mergedFiles);
    if (!mergedFiles.empty()) {
        storage.saveCommitFiles(merged->id, mergedFiles);
    }
    saveState();

    cout << "[Merge Commit #" << merged->id << "] " << merged->message << "\n";
    return 0;
}