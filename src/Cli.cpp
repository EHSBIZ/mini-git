#include "../include/Cli.hpp"
#include "../include/FileSystemUtils.h"
#include <iostream>
#include <filesystem>
#include <ctime>
#include <cstddef>
#include <functional>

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
         << "  minigit commit -m <message>\n"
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
    storage.loadQueueStack(undoStack, "undo_snapshots.txt");
    storage.loadStringStack(undoActions, "undo_actions.txt");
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
    std::function<void(int, int)> restoreChainFrom = [&](int id, int depth) {
        if (id <= 0 || depth > 4096 || commitList.findCommitById(id) != nullptr) return;
        CommitNode node;
        Queue files;
        if (!storage.loadCommitNode(id, node, files)) return;
        restoreChainFrom(node.parentId, depth + 1);
        restoreChainFrom(node.secondParentId, depth + 1);
        commitList.restoreCommit(node.id, node.message, node.timestamp, node.parentId, node.secondParentId);
    };

    restoreChainFrom(headId, 0);

    Stack<BranchData> branchesRestore = branchesCopy;
    while (!branchesRestore.isEmpty()) {
        BranchData b = branchesRestore.top();
        branchesRestore.pop();

        if (b.headCommitId > 0)
            restoreChainFrom(b.headCommitId, 0);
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
    storage.saveQueueStack(undoStack, "undo_snapshots.txt");
    storage.saveStringStack(undoActions, "undo_actions.txt");
    storage.saveQueueStack(stashStack, "stash.txt");

    CommitNode* head = commitList.getHeadCommit();
    int headId = (head != nullptr) ? head->id : -1;
    int nextId = commitList.getNextId();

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
    undoStack.push(stagingQueue);
    undoActions.push("add");
    stagingQueue.updateOrPush(meta);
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
    if (message.empty() || message == "-m") {
        cerr << "Error: Commit message cannot be empty. Use 'minigit commit -m <message>'.\n";
        return 1;
    }
    if (stagingQueue.empty()) {
        cerr << "Error: Nothing staged to commit.\n";
        return 1;
    }

    Queue refreshed;
    Queue::Iterator stagedFiles = stagingQueue.getIterator();
    while (stagedFiles.hasNext()) {
        FileMeta item = stagedFiles.getCurrent();
        if (!fileExists(item.getPath())) {
            cerr << "Error: Staged file '" << item.getPath() << "' no longer exists.\n";
            return 1;
        }
        refreshed.updateOrPush(getFileMeta(item.getPath()));
        stagedFiles.next();
    }
    stagingQueue = refreshed;

    CommitNode* node = commitList.createCommit(message, static_cast<long long>(time(nullptr)));
    if (node == nullptr) {
        cerr << "Error: Failed to create commit node.\n";
        return 1;
    }

    if (!storage.saveCommitNode(*node, stagingQueue) || !storage.saveCommitFiles(node->id, stagingQueue)) {
        cerr << "Error: Failed to persist commit files.\n";
        return 1;
    }

    stagingQueue.clear();

    while (!undoStack.isEmpty()) {
        undoStack.pop();
    }
    undoActions.clear();

    saveState();

    cout << "[Commit #" << node->id << "] " << node->message
         << " (parent: " << node->parentId << ")\n";
    return 0;
}

int Cli::handleBranch(const string& name, bool sortAlpha) {
    if (!name.empty()) {
        BranchNode* existing = commitList.getBranchesHead();
        while (existing != nullptr && existing->name != name) existing = existing->next;
        if (existing != nullptr) {
            cout << "Branch '" << name << "' already exists.\n";
            return 0;
        }
        undoStack.push(stagingQueue);
        undoActions.push("branch:" + name);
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

        CommitNode* currentHead = commitList.getHeadCommit();
        int previousId = currentHead != nullptr ? currentHead->id : -1;
        undoStack.push(stagingQueue);
        undoActions.push("checkout|" + string(commitList.getIsDetached() ? "1|" : "0|") + to_string(previousId) + "|" + commitList.getCurrentBranch());
        if (!restoreWorkingTree(id, previousId)) {
            undoStack.pop(); undoActions.pop();
            cerr << "Error: Failed to restore files for commit #" << id << ".\n";
            return 1;
        }
        if (!commitList.checkoutCommit(id)) {
            undoStack.pop(); undoActions.pop();
            cerr << "Error: Commit #" << id << " is not reachable in the loaded graph.\n";
            return 1;
        }
        saveState();
        cout << "HEAD detached at commit #" << id << ".\n";
        return 0;
    }

    CommitNode* currentHead = commitList.getHeadCommit();
    int previousId = currentHead != nullptr ? currentHead->id : -1;
    bool previousDetached = commitList.getIsDetached();
    string previousBranch = commitList.getCurrentBranch();
    if (target == previousBranch && !previousDetached) {
        cout << "Already on branch '" << target << "'.\n";
        return 0;
    }
    if (!commitList.checkoutBranch(target)) {
        cerr << "Error: Branch '" << target << "' not found.\n";
        return 1;
    }

    CommitNode* head = commitList.getHeadCommit();
    int targetId = head != nullptr ? head->id : -1;
    if (!restoreWorkingTree(targetId, previousId)) {
        if (previousDetached && previousId > 0) commitList.checkoutCommit(previousId);
        else commitList.checkoutBranch(previousBranch);
        cerr << "Error: Failed to restore files for branch '" << target << "'.\n";
        return 1;
    }

    undoStack.push(stagingQueue);
    undoActions.push("checkout|" + string(previousDetached ? "1|" : "0|") + to_string(previousId) + "|" + previousBranch);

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

    size_t capacity = 32;
    CommitNode** commits = new CommitNode*[capacity];
    size_t count = 0;

    std::function<void(int, int)> visit = [&](int id, int depth) {
        if (id <= 0 || depth > 4096) return;
        for (size_t i = 0; i < count; ++i) if (commits[i]->id == id) return;
        CommitNode* node = new CommitNode();
        Queue files;

        if (!storage.loadCommitNode(id, *node, files)) {
            delete node;
            return;
        }

        if (CommitNode* memNode = commitList.findCommitById(node->id)) {
            node->parent = memNode->parent;
            node->secondParent = memNode->secondParent;
        }

        if (count == capacity) {
            size_t newCapacity = capacity * 2;
            CommitNode** grown = new CommitNode*[newCapacity];
            for (size_t i = 0; i < count; ++i) grown[i] = commits[i];
            delete[] commits;
            commits = grown;
            capacity = newCapacity;
        }
        commits[count++] = node;
        visit(node->parentId, depth + 1);
        visit(node->secondParentId, depth + 1);
    };
    visit(head->id, 0);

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
    Queue tracked;
    CommitNode* head = commitList.getHeadCommit();
    if (head != nullptr) collectTrackedFiles(head->id, tracked);
    Queue::Iterator staged = stagingQueue.getIterator();
    while (staged.hasNext()) { tracked.updateOrPush(staged.getCurrent()); staged.next(); }

    size_t count = tracked.size();

    if (count == 0) {
        cout << "No staged files.\n";
        return 0;
    }

    FileMeta* files = new FileMeta[count];
    Queue::Iterator it = tracked.getIterator();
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
    if (undoActions.isEmpty() || undoStack.isEmpty()) {
        cout << "Nothing to undo.\n";
        return 0;
    }

    string action = undoActions.top();
    undoActions.pop();
    Queue previous = undoStack.top();
    undoStack.pop();
    stagingQueue = previous;

    if (action.rfind("branch:", 0) == 0) {
        string branchName = action.substr(7);
        if (!commitList.deleteBranch(branchName)) {
            cerr << "Error: Could not undo creation of branch '" << branchName << "'.\n";
            return 1;
        }
    } else if (action.rfind("checkout|", 0) == 0) {
        size_t first = action.find('|', 9);
        size_t second = action.find('|', first + 1);
        if (first == string::npos || second == string::npos) {
            cerr << "Error: Invalid persisted undo record.\n";
            return 1;
        }
        bool wasDetached = action.substr(9, first - 9) == "1";
        int previousId = stoi(action.substr(first + 1, second - first - 1));
        string previousBranch = action.substr(second + 1);
        CommitNode* currentHead = commitList.getHeadCommit();
        int currentId = currentHead != nullptr ? currentHead->id : -1;
        bool restored = wasDetached ? (previousId > 0 && commitList.checkoutCommit(previousId))
                                    : commitList.checkoutBranch(previousBranch);
        if (!restored || !restoreWorkingTree(previousId, currentId)) {
            cerr << "Error: Could not restore the previous checkout state.\n";
            return 1;
        }
    }
    saveState();
    cout << "Undid the last " << action.substr(0, action.find_first_of(":|")) << " operation.\n";
    return 0;
}

int Cli::handleStash(const string& subcmd) {
    if (subcmd == "pop") {
        if (stashStack.isEmpty()) {
            cout << "Stash is empty.\n";
            return 0;
        }

        int stashId = -stashStack.size();
        Queue restored = stashStack.top();
        if (!storage.restoreCommitFiles(stashId, restored)) {
            cerr << "Error: Failed to restore stashed files.\n";
            return 1;
        }
        stagingQueue = restored;
        stashStack.pop();
        undoStack.clear();
        undoActions.clear();
        saveState();
        cout << "Popped stash (" << stagingQueue.size() << " files).\n";
        return 0;
    }

    Queue stashFiles = stagingQueue;
    CommitNode* head = commitList.getHeadCommit();
    Queue committedFiles;
    if (head != nullptr) collectTrackedFiles(head->id, committedFiles);
    Queue::Iterator committed = committedFiles.getIterator();
    while (committed.hasNext()) {
        FileMeta baseline = committed.getCurrent();
        if (fileExists(baseline.getPath())) {
            FileMeta working = getFileMeta(baseline.getPath());
            if (!(working == baseline)) stashFiles.updateOrPush(working);
        }
        committed.next();
    }
    Queue::Iterator stagedFiles = stagingQueue.getIterator();
    while (stagedFiles.hasNext()) {
        FileMeta staged = stagedFiles.getCurrent();
        if (fileExists(staged.getPath())) stashFiles.updateOrPush(getFileMeta(staged.getPath()));
        stagedFiles.next();
    }

    if (stashFiles.empty()) {
        cout << "Nothing to stash.\n";
        return 0;
    }

    int stashId = -(stashStack.size() + 1);
    if (!storage.saveCommitFiles(stashId, stashFiles)) {
        cerr << "Error: Failed to save stashed files.\n";
        return 1;
    }
    stashStack.push(stashFiles);
    stagingQueue.clear();
    Queue::Iterator staged = stashFiles.getIterator();
    while (staged.hasNext()) {
        FileMeta item = staged.getCurrent();
        if (!committedFiles.contains(item.getPath())) {
            std::error_code error;
            fs::remove(item.getPath(), error);
            if (error) {
                cerr << "Error: Could not remove stashed file '" << item.getPath() << "'.\n";
                return 1;
            }
        }
        staged.next();
    }
    if (head != nullptr && !restoreWorkingTree(head->id, head->id)) {
        cerr << "Error: Stash saved, but committed files could not be restored.\n";
        return 1;
    }
    undoStack.clear();
    undoActions.clear();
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
            cerr << "Error: Usage 'minigit commit -m <message>'.\n";
            return 1;
        }
        int firstMessageArg = (string(argv[2]) == "-m") ? 3 : 2;
        if (firstMessageArg >= argc) {
            cerr << "Error: Missing commit message.\n";
            return 1;
        }
        string message = argv[firstMessageArg++];
        while (firstMessageArg < argc) message += " " + string(argv[firstMessageArg++]);
        return handleCommit(message);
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
        if (argc > 3 || (argc == 3 && string(argv[2]) != "--date-order")) {
            cerr << "Error: Usage 'minigit log [--date-order]'.\n";
            return 1;
        }
        bool dateOrder = (argc < 3) || (string(argv[2]) == "--date-order");
        return handleLog(dateOrder);
    }

    if (command == "ls-files") {
        if (argc > 3 || (argc == 3 && string(argv[2]) != "--sort=size")) {
            cerr << "Error: Usage 'minigit ls-files [--sort=size]'.\n";
            return 1;
        }
        bool sortBySize = (argc >= 3) && (string(argv[2]) == "--sort=size");
        return handleLsFiles(sortBySize);
    }

    if (command == "undo")
        return handleUndo();

    if (command == "stash") {
        string sub = (argc >= 3) ? argv[2] : "push";
        if (argc > 3 || (sub != "push" && sub != "pop")) {
            cerr << "Error: Usage 'minigit stash [push|pop]'.\n";
            return 1;
        }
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

void Cli::collectTrackedFiles(int commitId, Queue& files, int depth) const {
    Queue visited;
    collectTrackedFilesImpl(commitId, files, visited, depth);
}

void Cli::collectTrackedFilesImpl(int commitId, Queue& files, Queue& visited, int depth) const {
    if (commitId <= 0 || depth > 4096) return;
    string key = "commit:" + to_string(commitId);
    if (visited.contains(key)) return;
    visited.push(FileMeta(key, 0, ""));
    CommitNode node;
    Queue delta;
    if (!storage.loadCommitNode(commitId, node, delta)) return;
    collectTrackedFilesImpl(node.secondParentId, files, visited, depth + 1);
    collectTrackedFilesImpl(node.parentId, files, visited, depth + 1);
    Queue::Iterator it = delta.getIterator();
    while (it.hasNext()) { files.updateOrPush(it.getCurrent()); it.next(); }
}

bool Cli::restoreWorkingTree(int targetCommitId, int previousCommitId) const {
    Queue targetFiles;
    Queue previousFiles;
    if (targetCommitId > 0) collectTrackedFiles(targetCommitId, targetFiles);
    if (previousCommitId > 0) collectTrackedFiles(previousCommitId, previousFiles);

    Queue::Iterator previous = previousFiles.getIterator();
    while (previous.hasNext()) {
        FileMeta item = previous.getCurrent();
        if (!targetFiles.contains(item.getPath())) {
            std::error_code error;
            fs::remove(item.getPath(), error);
            if (error) return false;
        }
        previous.next();
    }
    return targetCommitId <= 0 || storage.restoreCommitFiles(targetCommitId, targetFiles);
}

int Cli::handleMerge(const string& branchName) {
    if (commitList.getIsDetached()) {
        cerr << "Error: Merge requires an attached branch HEAD.\n";
        return 1;
    }
    if (branchName.empty()) {
        cerr << "Error: Missing branch name for 'merge'.\n";
        return 1;
    }

    if (branchName == commitList.getCurrentBranch()) {
        cout << "Already up to date.\n";
        return 0;
    }

    if (!stagingQueue.empty()) {
        cerr << "Error: Commit or stash staged files before merging.\n";
        return 1;
    }

    CommitNode* before = commitList.getHeadCommit();
    BranchNode* targetBranch = commitList.getBranchesHead();
    while (targetBranch != nullptr && targetBranch->name != branchName) targetBranch = targetBranch->next;
    if (targetBranch == nullptr || targetBranch->head == nullptr) {
        cerr << "Error: Branch '" << branchName << "' has no commit to merge.\n";
        return 1;
    }

    Queue currentTree;
    Queue targetTree;
    collectTrackedFiles(before->id, currentTree);
    collectTrackedFiles(targetBranch->head->id, targetTree);
    CommitNode* baseNode = commitList.findCommonAncestorDFS(before, targetBranch->head);
    Queue baseTree;
    if (baseNode != nullptr) collectTrackedFiles(baseNode->id, baseTree);

    auto findFile = [](const Queue& queue, const string& path, FileMeta& result) {
        Queue::Iterator it = queue.getIterator();
        while (it.hasNext()) {
            FileMeta item = it.getCurrent();
            if (item.getPath() == path) { result = item; return true; }
            it.next();
        }
        return false;
    };

    Queue mergedFiles = currentTree;
    Queue::Iterator targetIt = targetTree.getIterator();
    while (targetIt.hasNext()) {
        FileMeta targetFile = targetIt.getCurrent();
        FileMeta baseFile, currentFile;
        bool inBase = findFile(baseTree, targetFile.getPath(), baseFile);
        bool inCurrent = findFile(currentTree, targetFile.getPath(), currentFile);
        bool targetChanged = !inBase || !(targetFile == baseFile);
        bool currentChanged = inBase ? (!inCurrent || !(currentFile == baseFile)) : inCurrent;
        if (targetChanged && currentChanged && (!inCurrent || !(currentFile == targetFile))) {
            cerr << "Error: Merge conflict in '" << targetFile.getPath() << "'. Resolve it and commit before merging.\n";
            return 1;
        }
        if (targetChanged && !currentChanged) mergedFiles.updateOrPush(targetFile);
        else if (!inCurrent) mergedFiles.updateOrPush(targetFile);
        targetIt.next();
    }

    string msg = "Merge branch '" + branchName + "' into " + commitList.getCurrentBranch();
    CommitNode* merged = commitList.mergeBranch(branchName, msg, static_cast<long long>(time(nullptr)));

    if (merged == nullptr) {
        cerr << "Error: Cannot merge branch '" << branchName << "'.\n";
        return 1;
    }

    if ((before != nullptr && merged->id == before->id) || merged->secondParent == nullptr) {
        if (merged->id != (before != nullptr ? before->id : -1)) {
            if (!restoreWorkingTree(merged->id, before != nullptr ? before->id : -1)) {
                cerr << "Error: Fast-forward succeeded, but file restoration failed.\n";
                return 1;
            }
        }
        saveState();
        cout << ((before != nullptr && merged->id == before->id) ? "Already up to date.\n" : "Fast-forward completed.\n");
        return 0;
    }

    if (!storage.saveCommitNode(*merged, mergedFiles) ||
        (!mergedFiles.empty() && !storage.saveCommitFiles(merged->id, mergedFiles))) {
        cerr << "Error: Failed to persist merge commit.\n";
        return 1;
    }
    if (!restoreWorkingTree(merged->id, before != nullptr ? before->id : -1)) {
        cerr << "Error: Merge commit was saved, but its files could not be restored.\n";
        return 1;
    }
    stagingQueue.clear();
    undoStack.clear();
    undoActions.clear();
    saveState();

    cout << "[Merge Commit #" << merged->id << "] " << merged->message << "\n";
    return 0;
}
