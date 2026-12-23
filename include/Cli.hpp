#pragma once
#include "CommitList.hpp"
#include "Storage.h"
#include "Queue.h"
#include "Stack.h"
#include "IgnoreManager.h"
#include "Sorting.hpp"
#include <string>

class Cli {
public:
    int run(int argc, char* argv[]);

private:
    Storage storage{".minigit"};
    CommitList commitList;
    Queue stagingQueue;
    Stack<Queue> undoStack;
    Stack<std::string> undoActions;
    Stack<Queue> stashStack;
    IgnoreManager ignoreManager;

    bool repoExists() const;
    void loadState();
    void saveState() const;

    int handleInit();
    int handleAdd(const std::string& filename);
    int handleStatus();
    int handleCommit(const std::string& message);
    int handleBranch(const std::string& name, bool sortAlpha = true);
    int handleCheckout(const std::string& target);
    int handleUndo();
    int handleStash(const std::string& subcmd);
    int handleGc();
    int handleLog(bool dateOrder = true);
    int handleLsFiles(bool sortBySize = false);
    int handleMerge(const std::string& branchName);
    void collectTrackedFiles(int commitId, Queue& files, int depth = 0) const;
    void collectTrackedFilesImpl(int commitId, Queue& files, Queue& visited, int depth) const;
    bool restoreWorkingTree(int targetCommitId, int previousCommitId) const;
    void printUsage() const;
};
