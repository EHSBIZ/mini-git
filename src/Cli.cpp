#include "../include/Cli.hpp"
#include <iostream>
#include <filesystem>
using namespace std;

namespace fs = filesystem;

bool Cli::repoExists() const {
    return fs::exists(".minigit") && fs::is_directory(".minigit");
}

void Cli::printUsage() const {
    cout << "Usage:\n"
              << "  minigit init\n"
              << "  minigit add <filename>\n"
              << "  minigit status\n";
}

int Cli::handleInit() {
    if (repoExists()) {
        cout << "Warning: Repository already initialized (.minigit exists).\n";
        return 0;
    }

    error_code ec;
    if (!fs::create_directory(".minigit", ec)) {
        cerr << "Error: Failed to create .minigit directory (" << ec.message() << ").\n";
        return 1;
    }

    fs::create_directories(".minigit/objects", ec);
    cout << "Initialized empty Mini-Git repository in .minigit/\n";
    return 0;
}

int Cli::handleAdd(const string& filename) {
    if (filename.empty()) {
        cerr << "Error: Missing filename for 'add'.\n";
        return 1;
    }

    if (!fs::exists(filename) || fs::is_directory(filename)) {
        cerr << "Error: File '" << filename << "' does not exist.\n";
        return 1;
    }

    cout << "[Staging] Ready to enqueue file: " << filename << "\n";
    return 0;
}

int Cli::handleStatus() {
    cout << "[Status] Staging area check (connected to Queue iterator in next step).\n";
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

    if (command == "add") {
        if (argc < 3) {
            cerr << "Error: Usage 'minigit add <filename>'.\n";
            return 1;
        }
        return handleAdd(argv[2]);
    } 
    
    else if (command == "status") 
        return handleStatus();

    else if (command == "commit") {
        if (argc < 3) {
            std::cerr << "Error: Usage 'minigit commit <message>'.\n";
            return 1;
        }

        return handleCommit(argv[2]);
    } 
    
    else if (command == "branch") {
        std::string name = (argc >= 3) ? argv[2] : "";

        return handleBranch(name);
    } 
    
    else if (command == "checkout") {
        if (argc < 3) {
            std::cerr << "Error: Usage 'minigit checkout <branch|id>'.\n";
            return 1;
        }
        
        return handleCheckout(argv[2]);
    }
    
    else {
        cerr << "Error: Unknown command '" << command << "'.\n";
        printUsage();
        return 1;
    }
}

int Cli::handleCommit(const std::string& message) {
    CommitNode* node = commitList.createCommit(message, 0);
    std::cout << "[Commit #" << node->id << "] " << node->message
              << " (parent: " << node->parentId << ")\n";
    return 0;
}

int Cli::handleBranch(const std::string& name) {
    if (name.empty()) {
        BranchNode* cur = commitList.getBranchesHead();
        while (cur != nullptr) {
            std::cout << (cur->name == commitList.getCurrentBranch() ? "* " : "  ")
                      << cur->name << "\n";
            cur = cur->next;
        }
        
        return 0;
    }

    commitList.createBranch(name);
    std::cout << "Branch '" << name << "' created.\n";
    return 0;
}

int Cli::handleCheckout(const std::string& target) {
    bool isNumber = !target.empty();

    for (char c : target) {
        if (c < '0' || c > '9') {
            isNumber = false;
            break;
        }
    }

    if (isNumber) {
        int id = std::stoi(target);
        if (!commitList.checkoutCommit(id)) {
            std::cerr << "Error: Commit #" << id << " not found.\n";
            return 1;
        }

        std::cout << "HEAD detached at commit #" << id << ".\n";
        return 0;
    }

    if (!commitList.checkoutBranch(target)) {
        std::cerr << "Error: Branch '" << target << "' not found.\n";
        return 1;
    }

    std::cout << "Switched to branch '" << target << "'.\n";
    return 0;
}