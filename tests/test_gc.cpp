//
// Created by Nikan on 12/22/2026.
//

#include "Storage.h"
#include <iostream>
#include <filesystem>

using namespace std;

int passed = 0;
int failed = 0;

void check(bool condition, const string& testName) {
    if (condition) {
        cout << "[PASS] " << testName << "\n";
        passed++;
    } else {
        cout << "[FAIL] " << testName << "\n";
        failed++;
    }
}

CommitNode makeCommit(int id, int parentId, const string& msg) {
    CommitNode node;
    node.id = id;
    node.parentId = parentId;
    node.message = msg;
    node.timestamp = 1700000000LL + id;
    return node;
}

int main() {
    string testRepo = "test_gc_repo";
    filesystem::remove_all(testRepo);

    Storage storage(testRepo);
    check(storage.initStorage() == true, "Storage initialized for GC test");

    // ۱. تست روی مخزن خالی (قبل از اولین کامیت)
    storage.saveHead("main", false, -1, 1);
    check(storage.runGarbageCollection() == 0, "GC on empty repo deletes 0 commits");

    // ۲. ساخت گراف کامیت‌ها:
    //   1 -> 2 -> 3 -> 4    (main به 2 ریست شده، پس 3 و 4 یتیم هستند)
    //        \-> 5 -> 6     (شاخه feature روی 6 است -> زنده)
    //        \-> 7 -> 8     (HEAD به صورت Detached روی 7 است -> 7 زنده، 8 یتیم)
    Queue emptyFiles;
    storage.saveCommitNode(makeCommit(1, -1, "c1"), emptyFiles);
    storage.saveCommitNode(makeCommit(2,  1, "c2"), emptyFiles);
    storage.saveCommitNode(makeCommit(3,  2, "c3 orphan"), emptyFiles);
    storage.saveCommitNode(makeCommit(4,  3, "c4 orphan"), emptyFiles);
    storage.saveCommitNode(makeCommit(5,  2, "c5 feature"), emptyFiles);
    storage.saveCommitNode(makeCommit(6,  5, "c6 feature"), emptyFiles);
    storage.saveCommitNode(makeCommit(7,  2, "c7 detached head"), emptyFiles);
    storage.saveCommitNode(makeCommit(8,  7, "c8 orphan after detached"), emptyFiles);

    // ثبت شاخه‌ها: main -> 2 و feature -> 6
    Stack<BranchData> branches;
    branches.push(BranchData("main", 2));
    branches.push(BranchData("feature", 6));
    storage.saveBranches(branches);

    // تنظیم HEAD روی حالت Detached در کامیت 7 (nextId = 9)
    storage.saveHead("", true, 7, 9);

    // ۳. اجرای GC
    int deleted = storage.runGarbageCollection();
    check(deleted == 3, "GC deleted exactly 3 orphan commits (3, 4, 8)");

    // ۴. بررسی زنده ماندن کامیت‌های قابل‌دسترس
    check(storage.commitExists(1) == true, "Commit 1 (root) preserved");
    check(storage.commitExists(2) == true, "Commit 2 (main) preserved");
    check(storage.commitExists(5) == true, "Commit 5 (feature ancestor) preserved");
    check(storage.commitExists(6) == true, "Commit 6 (feature head) preserved");
    check(storage.commitExists(7) == true, "Commit 7 (Detached HEAD) preserved");

    // ۵. بررسی حذف شدن یتیم‌ها
    check(storage.commitExists(3) == false, "Commit 3 (orphan) deleted");
    check(storage.commitExists(4) == false, "Commit 4 (orphan) deleted");
    check(storage.commitExists(8) == false, "Commit 8 (orphan child of detached) deleted");

    // ۶. اجرای مجدد GC (باید هیچ چیزی حذف نکند)
    check(storage.runGarbageCollection() == 0, "Second GC run deletes 0 commits");

    // A merge commit keeps both parent histories reachable.
    CommitNode mergeNode = makeCommit(9, 2, "merge commit");
    mergeNode.secondParentId = 6;
    check(storage.saveCommitNode(mergeNode, emptyFiles), "Merge metadata saved for second-parent GC test");
    Stack<BranchData> mergedBranches;
    mergedBranches.push(BranchData("main", 9));
    storage.saveBranches(mergedBranches);
    storage.saveHead("main", false, 9, 10);
    check(storage.runGarbageCollection() == 1, "GC removes only the now-unreferenced detached chain");
    check(storage.commitExists(2) && storage.commitExists(5) && storage.commitExists(6) && storage.commitExists(9),
          "GC retains ancestors from both merge parents");
    check(!storage.commitExists(7), "GC removes old detached head after it loses all references");

    filesystem::remove_all(testRepo);

    cout << "\nSummary: " << passed << " passed, " << failed << " failed.\n";
    return failed == 0 ? 0 : 1;
}
