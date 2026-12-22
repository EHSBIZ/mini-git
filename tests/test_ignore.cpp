//
// Created by Nikan on 12/22/2026.
//

#include "IgnoreManager.h"
#include <iostream>
#include <fstream>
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

int main() {
    string testDir = "test_ignore_env";
    filesystem::remove_all(testDir);
    filesystem::create_directories(testDir);

    string ignorePath = testDir + "/.minigitignore";

    // ۱. تست نبودن فایل .minigitignore
    IgnoreManager mgr;
    check(mgr.loadFromFile(ignorePath) == false, "Returns false when .minigitignore does not exist");
    check(mgr.isEmpty() == true, "Rules list is empty when file is missing");
    check(mgr.isIgnored("src/main.cpp") == false, "Nothing ignored when no rules loaded");

    // ۲. ساخت فایل .minigitignore با قوانین نامرتب، کامنت، خط خالی و فاصله اضافه
    {
        ofstream out(ignorePath);
        out << "# Build outputs\n";
        out << "   *.exe   \n";
        out << "*.o\n";
        out << "\n";
        out << "build/\n";
        out << "secret.txt\n";
        out << "docs/draft.txt\n";
        out << ".idea/\n";
        out << "  # Another comment\n";
        out << "*.log\n";
        out << "temp_dir\n";
        out << "a.tmp\n";
        out << "z.tmp\n";
    }

    check(mgr.loadFromFile(ignorePath) == true, "loadFromFile succeeded");
    check(mgr.size() == 10, "Loaded exactly 10 rules (comments and blank lines skipped)");

    // ۳. تست تطابق نام دقیق و مسیر کامل
    check(mgr.isIgnored("secret.txt") == true, "Exact file name ignored");
    check(mgr.isIgnored("folder/secret.txt") == true, "Exact file name inside subfolder ignored");
    check(mgr.isIgnored("docs/draft.txt") == true, "Exact relative path ignored");
    check(mgr.isIgnored("docs/final.txt") == false, "Unlisted file in same folder not ignored");

    // ۴. تست پسوندها (*.exe, *.o, *.log)
    check(mgr.isIgnored("minigit.exe") == true, "Extension *.exe ignored");
    check(mgr.isIgnored("src/app.o") == true, "Extension *.o in subfolder ignored");
    check(mgr.isIgnored("logs/debug.log") == true, "Extension *.log ignored");
    check(mgr.isIgnored("src/main.cpp") == false, "C++ source file not ignored");

    // ۵. تست پوشه‌ها و مسیرهای ویندوزی با بک‌اسلش و ./
    check(mgr.isIgnored("build/output.bin") == true, "File inside build/ ignored");
    check(mgr.isIgnored("sub/build/deep/file.txt") == true, "Nested build/ folder ignored");
    check(mgr.isIgnored(".idea\\workspace.xml") == true, "Windows backslash path in .idea/ ignored");
    check(mgr.isIgnored("./temp_dir/cache.dat") == true, "Leading ./ path in temp_dir ignored");

    // ۶. تست مرزهای آرایه مرتب (اولین و آخرین قانون برای اطمینان از درستی Binary Search)
    check(mgr.isIgnored("a.tmp") == true, "Rule near start of sorted array found");
    check(mgr.isIgnored("z.tmp") == true, "Rule at end of sorted array found");

    // ۷. تست Copy Constructor (اطمینان از Deep Copy)
    IgnoreManager mgrCopy(mgr);
    mgr.clear();
    check(mgr.isEmpty() == true, "Original cleared");
    check(mgrCopy.size() == 10 && mgrCopy.isIgnored("app.exe") == true, "Deep copy remains intact");

    filesystem::remove_all(testDir);

    cout << "\nSummary: " << passed << " passed, " << failed << " failed.\n";
    return failed == 0 ? 0 : 1;
}