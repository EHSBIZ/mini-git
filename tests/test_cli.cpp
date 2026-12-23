#include "Cli.hpp"
#include "Storage.h"
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <iostream>
#include <string>

using namespace std;
namespace fs = std::filesystem;

static int runCli(initializer_list<const char*> values) {
    char* argv[8];
    int argc = 0;
    for (const char* value : values) argv[argc++] = const_cast<char*>(value);
    Cli cli;
    return cli.run(argc, argv);
}

static void writeFile(const string& path, const string& contents) {
    ofstream out(path, ios::binary);
    out << contents;
}

int main() {
    int failed = 0;
    auto check = [&](bool ok, const string& name) {
        cout << (ok ? "[PASS] " : "[FAIL] ") << name << "\n";
        if (!ok) ++failed;
    };

    fs::path original = fs::current_path();
    fs::path repo = original / "test_cli_repo";
    fs::remove_all(repo);
    fs::create_directories(repo);
    fs::current_path(repo);

    check(runCli({"minigit", "init"}) == 0, "CLI init succeeds");
    writeFile("base.txt", "base");
    runCli({"minigit", "add", "base.txt"});
    check(runCli({"minigit", "commit", "-m", "root commit"}) == 0, "commit -m preserves a multi-word message");
    runCli({"minigit", "branch", "throwaway"});
    check(runCli({"minigit", "undo"}) == 0, "Undo removes the latest created branch");
    check(runCli({"minigit", "checkout", "throwaway"}) != 0, "Undone branch is no longer available");
    runCli({"minigit", "branch", "feature"});
    runCli({"minigit", "checkout", "feature"});
    writeFile("feature.txt", "feature-only");
    runCli({"minigit", "add", "feature.txt"});
    runCli({"minigit", "commit", "-m", "feature commit"});
    runCli({"minigit", "checkout", "master"});
    check(!fs::exists("feature.txt"), "Checkout removes a file tracked only on the previous branch");
    writeFile("main.txt", "main-only");
    runCli({"minigit", "add", "main.txt"});
    runCli({"minigit", "commit", "-m", "main commit"});
    runCli({"minigit", "checkout", "feature"});
    check(runCli({"minigit", "undo"}) == 0, "Undo restores the previous branch checkout");
    check(fs::exists("main.txt") && !fs::exists("feature.txt"), "Checkout undo restores the prior branch worktree");
    check(runCli({"minigit", "merge", "feature"}) == 0, "CLI merges disjoint branch changes");

    Storage storage(".minigit");
    CommitNode mergeNode;
    Queue mergeFiles;
    check(storage.loadCommitNode(4, mergeNode, mergeFiles) && mergeNode.secondParentId == 2,
          "Merge commit persists its second parent");
    check(fs::exists("feature.txt") && fs::exists("main.txt"), "Merge restores files from both branches");
    Queue tracked;
    CommitNode current;
    Queue delta;
    check(storage.loadCommitNode(4, current, delta), "Merged history is readable after a fresh CLI invocation");
    check(runCli({"minigit", "checkout", "1"}) == 0, "Checkout by commit ID succeeds");
    check(!fs::exists("feature.txt") && !fs::exists("main.txt"), "Commit checkout removes files absent from target tree");
    check(runCli({"minigit", "checkout", "master"}) == 0, "Checkout from detached HEAD back to branch succeeds");
    check(fs::exists("feature.txt") && fs::exists("main.txt"), "Branch checkout restores complete merged tree");

    writeFile("undo.txt", "old");
    runCli({"minigit", "add", "undo.txt"});
    writeFile("undo.txt", "new longer value");
    writeFile("undo.txt", "stash-data");
    runCli({"minigit", "add", "undo.txt"});
    check(runCli({"minigit", "undo"}) == 0, "Undo restores staging snapshot before last add");
    check(storage.loadQueue(tracked, "staging.txt") && tracked.size() == 1 && tracked.front().getSize() == 3,
          "Undo restores previous metadata for a re-added path");
    runCli({"minigit", "undo"});
    check(storage.loadQueue(tracked, "staging.txt") && tracked.empty(), "Undo restores empty staging snapshot");

    runCli({"minigit", "add", "undo.txt"});
    runCli({"minigit", "stash", "push"});
    check(storage.loadQueue(tracked, "staging.txt") && tracked.empty(), "Stash push clears staging");
    check(!fs::exists("undo.txt"), "Stash push removes a stashed untracked staged file from the worktree");
    runCli({"minigit", "stash", "pop"});
    check(storage.loadQueue(tracked, "staging.txt") && tracked.size() == 1, "Stash pop restores staging");
    check(fs::exists("undo.txt") && fs::file_size("undo.txt") == 10, "Stash pop restores stashed file contents");
    runCli({"minigit", "commit", "-m", "save popped stash"});
    writeFile("main.txt", "modified working copy");
    runCli({"minigit", "stash", "push"});
    check(fs::file_size("main.txt") == string("main-data").size(), "Stash push restores tracked file to committed content");
    runCli({"minigit", "stash", "pop"});
    check(fs::file_size("main.txt") == string("modified working copy").size(), "Stash pop restores tracked working-copy edits");

    fs::current_path(original);
    fs::path conflictRepo = original / "test_cli_conflict_repo";
    fs::remove_all(conflictRepo);
    fs::create_directories(conflictRepo);
    fs::current_path(conflictRepo);
    runCli({"minigit", "init"});
    writeFile("shared.txt", "base");
    runCli({"minigit", "add", "shared.txt"});
    runCli({"minigit", "commit", "-m", "base"});
    runCli({"minigit", "branch", "feature"});
    runCli({"minigit", "checkout", "feature"});
    writeFile("shared.txt", "feature version");
    runCli({"minigit", "add", "shared.txt"});
    runCli({"minigit", "commit", "-m", "feature version"});
    runCli({"minigit", "checkout", "master"});
    writeFile("shared.txt", "main version");
    runCli({"minigit", "add", "shared.txt"});
    runCli({"minigit", "commit", "-m", "main version"});
    check(runCli({"minigit", "merge", "feature"}) != 0, "CLI rejects a same-file merge conflict");
    check(!storage.commitExists(4), "Conflicted merge does not create a commit");

    fs::current_path(original);
    fs::remove_all(repo);
    fs::remove_all(conflictRepo);
    cout << "Summary: " << (failed == 0 ? "all CLI checks passed" : "one or more CLI checks failed") << ".\n";
    return failed == 0 ? 0 : 1;
}
