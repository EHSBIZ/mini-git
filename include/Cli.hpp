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
    Stack<std::string> undoStack;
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
    void printUsage() const;
};