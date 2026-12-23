#include "CommitList.hpp"
#include <iostream>
#include <string>

using namespace std;

int main() {
    int failed = 0;
    auto check = [&](bool ok, const string& name) {
        cout << (ok ? "[PASS] " : "[FAIL] ") << name << "\n";
        if (!ok) ++failed;
    };

    CommitList graph;
    CommitNode* root = graph.createCommit("root", 1);
    graph.createBranch("feature");
    CommitNode* mainCommit = graph.createCommit("main work", 2);
    graph.checkoutBranch("feature");
    CommitNode* featureCommit = graph.createCommit("feature work", 3);
    graph.checkoutBranch("master");

    check(graph.findCommonAncestorDFS(mainCommit, featureCommit) == root,
          "DFS finds common ancestor of diverged branches");
    CommitNode* merged = graph.mergeBranch("feature", "merge feature", 4);
    check(merged != nullptr && merged->parent == mainCommit && merged->secondParent == featureCommit,
          "Diverged merge creates a two-parent commit");
    check(merged != nullptr && merged->parentId == mainCommit->id && merged->secondParentId == featureCommit->id,
          "Merge commit stores both parent IDs");

    graph.createBranch("ahead");
    graph.createCommit("main advances", 5);
    graph.checkoutBranch("ahead");
    CommitNode* beforeFastForward = graph.getHeadCommit();
    CommitNode* fastForwarded = graph.mergeBranch("master", "unused", 6);
    check(fastForwarded != nullptr && fastForwarded != beforeFastForward && graph.getHeadCommit() == fastForwarded,
          "Merge fast-forwards when target is ahead");

    return failed == 0 ? 0 : 1;
}
