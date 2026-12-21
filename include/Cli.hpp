#pragma once
#include "CommitList.hpp"
#include <string>

class Cli {
public:
    int run(int argc, char* argv[]);

private:
    CommitList commitList;

    bool repoExists() const;
    int handleInit();
    int handleAdd(const std::string& filename);
    int handleStatus();
    int handleCommit(const std::string& message);
    int handleBranch(const std::string& name);
    int handleCheckout(const std::string& target);
    void printUsage() const;
};