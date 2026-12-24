//
// Created by Nikan on 12/24/2026.
//

#include "DeltaEngine.h"
#include "Storage.h"
#include "FileSystemUtils.h"
#include <iostream>
#include <fstream>
#include <filesystem>

using namespace std;

int passed = 0, failed = 0;

void check(bool cond, const string& name) {
    cout << (cond ? "[PASS] " : "[FAIL] ") << name << "\n";
    cond ? passed++ : failed++;
}

string makeBigText(int changedLine, const string& newText) {
    string s;
    for (int i = 1; i <= 200; i++) {
        s += (i == changedLine)
             ? (newText + "\n")
             : ("line_" + to_string(i) + ": standard repository text for delta test\n");
    }
    return s;
}

void writeDisk(const string& path, const string& data) {
    ofstream out(path, ios::binary);
    out.write(data.data(), static_cast<streamsize>(data.size()));
}

string readDisk(const string& path) {
    ifstream in(path, ios::binary);
    return string((istreambuf_iterator<char>(in)), istreambuf_iterator<char>());
}

string readTag(const string& objPath) {
    ifstream in(objPath, ios::binary);
    string tag;
    in >> tag;
    return tag;
}

CommitNode makeNode(int id, int parentId, const string& msg) {
    CommitNode n;
    n.id = id;
    n.parentId = parentId;
    n.secondParentId = -1;
    n.message = msg;
    n.timestamp = 1700000000LL + id;
    return n;
}

int main() {
    // ۱. تست مستقیم DeltaEngine (ویرایش، حذف، اضافه، فایل خالی و باینری)
    string out;
    check(DeltaEngine::applyDelta("Hello old world!", DeltaEngine::computeDelta("Hello old world!", "Hello new! world!"), out) && out == "Hello new! world!", "Edit in middle");
    check(DeltaEngine::applyDelta("abcdef", DeltaEngine::computeDelta("abcdef", "af"), out) && out == "af", "Delete from middle");
    check(DeltaEngine::applyDelta("", DeltaEngine::computeDelta("", "hello"), out) && out == "hello", "Empty to non-empty");
    string binNew("AB\0CD\nEF", 8);
    check(DeltaEngine::applyDelta("AB\0XY\nEF", DeltaEngine::computeDelta("AB\0XY\nEF", binNew), out) && out == binNew, "Binary data with null bytes");

    // ۲. تست یکپارچه روی Storage (زنجیره FULL -> 5x DELTA -> Keyframe FULL)
    string dir = "test_delta_env";
    filesystem::remove_all(dir);
    filesystem::create_directories(dir);

    string repo = dir + "/.minigit";
    string file = dir + "/big.txt";
    Storage storage(repo);
    storage.initStorage();

    string versions[8];
    Queue queues[8];

    // کامیت ۱: FULL
    versions[1] = makeBigText(-1, "");
    writeDisk(file, versions[1]);
    queues[1].push(getFileMeta(file));
    storage.saveCommitNode(makeNode(1, -1, "c1"), queues[1]);
    check(storage.saveCommitFiles(1, queues[1]), "Commit 1 saved");
    check(readTag(repo + "/objects/1/" + file) == "MINIGIT_FULL", "Commit 1 is MINIGIT_FULL");

    // کامیت‌های ۲ تا ۶: همه باید DELTA ذخیره شوند (عمق ۱ تا ۵)
    for (int id = 2; id <= 6; id++) {
        versions[id] = (id == 2) ? versions[1] : makeBigText(id * 20, "edited_in_" + to_string(id));
        writeDisk(file, versions[id]);
        queues[id].push(getFileMeta(file));
        storage.saveCommitNode(makeNode(id, id - 1, "c" + to_string(id)), queues[id]);
        check(storage.saveCommitFiles(id, queues[id]), "Commit " + to_string(id) + " saved");
        check(readTag(repo + "/objects/" + to_string(id) + "/" + file) == "MINIGIT_DELTA",
              "Commit " + to_string(id) + " is MINIGIT_DELTA");
    }

    // کامیت ۷: چون عمق به ۵ رسیده، باید خودکار به FULL (Keyframe) ریست شود
    versions[7] = makeBigText(150, "keyframe_7");
    writeDisk(file, versions[7]);
    queues[7].push(getFileMeta(file));
    storage.saveCommitNode(makeNode(7, 6, "c7"), queues[7]);
    check(storage.saveCommitFiles(7, queues[7]), "Commit 7 saved");
    check(readTag(repo + "/objects/7/" + file) == "MINIGIT_FULL", "Commit 7 reset to MINIGIT_FULL (Keyframe)");

    Stack<BranchData> branches;
    branches.push(BranchData("main", 7));
    storage.saveBranches(branches);
    storage.saveHead("main", false, 7, 8);

    // تست بازسازی دقیق کامیت‌های ۲ (بدون تغییر)، ۴ (وسط زنجیره)، ۶ (عمق ۵) و ۷ (Keyframe)
    check(storage.restoreCommitFiles(2, queues[2]) && readDisk(file) == versions[2], "Restore commit 2 exact match");
    check(storage.restoreCommitFiles(4, queues[4]) && readDisk(file) == versions[4], "Restore commit 4 exact match");
    check(storage.restoreCommitFiles(6, queues[6]) && readDisk(file) == versions[6], "Restore commit 6 exact match");
    check(storage.restoreCommitFiles(7, queues[7]) && readDisk(file) == versions[7], "Restore commit 7 exact match");

    // مقایسه حجم مصرفی دیسک برای ۶ کامیت اول
    uintmax_t fullBytes = 0, deltaBytes = 0;
    for (int id = 1; id <= 6; id++) {
        fullBytes += versions[id].size();
        deltaBytes += filesystem::file_size(repo + "/objects/" + to_string(id) + "/" + file);
    }
    check(deltaBytes < fullBytes / 3, "Delta storage used less than 1/3 of full copies");
    cout << "\n[Disk Comparison - 6 commits] Full: " << fullBytes << " bytes | Delta: " << deltaBytes << " bytes\n";

    filesystem::remove_all(dir);
    cout << "\nSummary: " << passed << " passed, " << failed << " failed.\n";
    return failed == 0 ? 0 : 1;
}