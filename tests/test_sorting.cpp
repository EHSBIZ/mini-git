#include "Sorting.hpp"
#include <iostream>
#include <string>

using namespace std;

int main() {
    int failed = 0;
    auto check = [&](bool ok, const string& name) {
        cout << (ok ? "[PASS] " : "[FAIL] ") << name << "\n";
        if (!ok) ++failed;
    };

    string names[] = {"zeta", "alpha", "middle"};
    Sorting::sortBranchesAlpha(names, 3);
    check(names[0] == "alpha" && names[1] == "middle" && names[2] == "zeta",
          "Branch insertion sort orders names alphabetically");

    CommitNode first, second, third;
    first.id = 1; first.timestamp = 100;
    second.id = 2; second.timestamp = 300;
    third.id = 3; third.timestamp = 200;
    CommitNode* commits[] = {&first, &second, &third};
    Sorting::sortCommitsByTime(commits, 3, true);
    check(commits[0] == &second && commits[1] == &third && commits[2] == &first,
          "Commit merge sort orders timestamps descending");

    FileMeta files[] = {FileMeta("large", 40, ""), FileMeta("small", 2, ""), FileMeta("mid", 12, "")};
    Sorting::sortFilesBySize(files, 3, false);
    check(files[0].getPath() == "small" && files[1].getPath() == "mid" && files[2].getPath() == "large",
          "Counting sort orders file sizes ascending");
    return failed == 0 ? 0 : 1;
}
