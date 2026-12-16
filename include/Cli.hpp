#pragma once
#include <string>

class Cli {
public:
    int run(int argc, char *argv[]);

private:
    bool repoExists() const;
    int handleInit();
    int handleAdd(const std::string &filename);
    int handleStatus();
    void printUsage() const;
};