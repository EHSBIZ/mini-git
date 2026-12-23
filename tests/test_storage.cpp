//
// Created by Nikan on 12/21/2026.
//

#include "Storage.h"
#include "FileSystemUtils.h"
#include <iostream>
#include <fstream>
#include <filesystem>

using namespace std;

void check(bool condition, const string& testName) {
    if (condition) {
        cout << "[PASS] " << testName << endl;
    } else {
        cout << "[FAIL] " << testName << endl;
    }
}

int main() {
    cout << "--- Running Phase 2 Storage Tests ---" << endl;

    string testEnv = "test_storage_env";
    filesystem::remove_all(testEnv); // پاکسازی اگر از تست قبلی مانده باشد

    Storage storage(testEnv + "/.minigit");
    check(storage.initStorage() == true, "Storage directories initialized");

    // 1. تست تولید ID یکتا
    string uid1 = generateUniqueId();
    string uid2 = generateUniqueId();
    check(!uid1.empty() && uid1 != uid2, "generateUniqueId produces distinct IDs");

    // 2. تست ذخیره و بازیابی Queue (شامل اسم فایل با فاصله)
    Queue originalQ;
    originalQ.push(FileMeta("main.cpp", 150, "12345"));
    originalQ.push(FileMeta("my folder/hello world.txt", 42, "98765"));

    check(storage.saveQueue(originalQ) == true, "saveQueue succeeded");

    Queue loadedQ;
    check(storage.loadQueue(loadedQ) == true, "loadQueue succeeded");
    check(loadedQ.size() == 2, "Loaded queue size is 2");
    check(loadedQ.front().getPath() == "main.cpp" && loadedQ.front().getSize() == 150,
          "First queue item preserved");
    check(loadedQ.back().getPath() == "my folder/hello world.txt" &&
          loadedQ.back().getChecksum() == "98765",
          "Second queue item with spaces preserved");

    // 3. تست ذخیره و بازیابی Stack<string> (چک کردن حفظ ترتیب LIFO)
    Stack<string> undoStack;
    undoStack.push("add main.cpp");
    undoStack.push("add Queue.h");
    undoStack.push("commit first version");

    check(storage.saveStringStack(undoStack) == true, "saveStringStack succeeded");

    Stack<string> loadedUndo;
    check(storage.loadStringStack(loadedUndo) == true, "loadStringStack succeeded");
    check(loadedUndo.size() == 3, "Loaded string stack size is 3");
    check(loadedUndo.top() == "commit first version", "LIFO top preserved");
    loadedUndo.pop();
    check(loadedUndo.top() == "add Queue.h", "LIFO second item preserved");
    loadedUndo.pop();
    check(loadedUndo.top() == "add main.cpp", "LIFO bottom item preserved");

    // 4. تست ذخیره و بازیابی Stack<Queue> (Stash)
    Queue snap1;
    snap1.push(FileMeta("a.txt", 10, "111"));

    Queue snap2;
    snap2.push(FileMeta("b.txt", 20, "222"));
    snap2.push(FileMeta("c.txt", 30, "333"));

    Stack<Queue> stashStack;
    stashStack.push(snap1);
    stashStack.push(snap2);

    check(storage.saveQueueStack(stashStack) == true, "saveQueueStack succeeded");

    Stack<Queue> loadedStash;
    check(storage.loadQueueStack(loadedStash) == true, "loadQueueStack succeeded");
    check(loadedStash.size() == 2, "Loaded stash stack has 2 queues");
    check(loadedStash.top().size() == 2 && loadedStash.top().back().getPath() == "c.txt",
          "Top stashed queue preserved");
    loadedStash.pop();
    check(loadedStash.top().size() == 1 && loadedStash.top().front().getPath() == "a.txt",
          "Bottom stashed queue preserved");

    // 5. تست ذخیره و بازیابی CommitNode + کپی و بازگردانی واقعی فایل روی دیسک
    string sampleFile = testEnv + "/sample.txt";
    ofstream outSample(sampleFile, ios::binary);
    outSample << "Original Version 1";
    outSample.close();

    FileMeta sampleMeta = getFileMeta(sampleFile);
    Queue commitFiles;
    commitFiles.push(sampleMeta);

    CommitNode node;
    node.id = 10;
    node.parentId = 9;
    node.timestamp = 1766320000;
    node.message = "Implement Phase 2 storage";
    node.secondParentId = 7;

    check(storage.saveCommitNode(node, commitFiles) == true, "saveCommitNode succeeded");
    check(storage.saveCommitFiles(node.id, commitFiles) == true, "saveCommitFiles backed up real file");

    // دست‌کاری فایل واقعی برای شبیه‌سازی تغییر فایل قبل از checkout
    ofstream editSample(sampleFile, ios::binary);
    editSample << "Changed Content!!!";
    editSample.close();

    check(calculateChecksum(sampleFile) != sampleMeta.getChecksum(),
          "Checksum changed after modifying file");

    CommitNode loadedNode;
    Queue loadedCommitFiles;
    check(storage.loadCommitNode(10, loadedNode, loadedCommitFiles) == true, "loadCommitNode succeeded");
    check(loadedNode.id == 10 && loadedNode.parentId == 9 && loadedNode.secondParentId == 7 &&
          loadedNode.timestamp == 1766320000 &&
          loadedNode.message == "Implement Phase 2 storage",
          "CommitNode metadata matches exactly");
    check(loadedCommitFiles.size() == 1 &&
          loadedCommitFiles.front().getChecksum() == sampleMeta.getChecksum(),
          "CommitNode file list restored");

    check(storage.restoreCommitFiles(10, loadedCommitFiles) == true, "restoreCommitFiles succeeded");
    check(calculateChecksum(sampleFile) == sampleMeta.getChecksum(),
          "Restored file checksum matches original version");

    // 6. تست ذخیره و بازیابی HEAD و nextId
    check(storage.saveHead("dev", true, 10, 11) == true, "saveHead succeeded");

    string branch;
    bool detached = false;
    int headId = -1, nextId = 0;
    check(storage.loadHead(branch, detached, headId, nextId) == true, "loadHead succeeded");
    check(branch == "dev" && detached == true && headId == 10 && nextId == 11,
          "HEAD and nextId restored accurately");

    // 7. تست خواندن کامیت ناموجود
    CommitNode missingNode;
    Queue missingFiles;
    check(storage.loadCommitNode(999, missingNode, missingFiles) == false,
          "Loading non-existent commit returns false");

      // 8. تست ذخیره و بازیابی لیست شاخه‌ها
      Stack<BranchData> branches;
      branches.push(BranchData("master", 10));
      branches.push(BranchData("dev", 5));
      branches.push(BranchData("feature ui", -1)); // شاخه با فاصله و بدون کامیت

      check(storage.saveBranches(branches) == true, "saveBranches succeeded");

      Stack<BranchData> loadedBranches;
      check(storage.loadBranches(loadedBranches) == true, "loadBranches succeeded");
      check(loadedBranches.size() == 3, "Loaded branches count is 3");
      check(loadedBranches.top().name == "feature ui" && loadedBranches.top().headCommitId == -1,
            "Top branch preserved accurately");
      loadedBranches.pop();
      check(loadedBranches.top().name == "dev" && loadedBranches.top().headCommitId == 5,
            "Second branch preserved accurately");
      loadedBranches.pop();
      check(loadedBranches.top().name == "master" && loadedBranches.top().headCommitId == 10,
            "Bottom branch preserved accurately");

      // 9. تست commitExists و deleteCommit روی کامیت شماره 10
      check(storage.commitExists(10) == true, "commitExists returns true for saved commit 10");
      check(storage.commitExists(999) == false, "commitExists returns false for missing commit");

      check(storage.deleteCommit(10) == true, "deleteCommit removes commit 10");
      check(storage.commitExists(10) == false, "commit 10 no longer exists after deleteCommit");
      check(filesystem::exists(testEnv + "/.minigit/objects/10") == false,
            "Commit 10 objects directory removed");
    // پاکسازی پوشه موقت تست
    filesystem::remove_all(testEnv);

    cout << "--- Storage Tests Finished ---" << endl;
    return 0;
}
