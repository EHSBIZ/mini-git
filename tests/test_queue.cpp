//
// Created by Nikan on 12/19/2026.
//
#include "Queue.h"
#include <iostream>
using namespace std;

void check(bool condition, const string& testName) {
    if (condition) {
        cout << "[PASS] " << testName << endl;
    } else {
        cout << "[FAIL] " << testName << endl;
    }
}

int main() {
    cout << "--- Running Circular Queue Tests ---" << endl;

    // 1. تست حالت اولیه (صف خالی)
    Queue q(4); // ظرفیت اولیه 4 (جا برای 3 عنصر قبل از resize)
    check(q.empty() == true, "Queue is empty initially");
    check(q.size() == 0, "Initial size is 0");
    q.pop(); // نباید کرش کند
    check(q.empty() == true, "Pop on empty queue does not crash");

    // 2. تست push و front و back
    FileMeta f1("a.txt", 10, "111");
    FileMeta f2("b.txt", 20, "222");
    FileMeta f3("c.txt", 30, "333");

    q.push(f1);
    q.push(f2);
    q.push(f3);

    check(q.empty() == false, "Queue is not empty after pushes");
    check(q.size() == 3, "Size is 3 after 3 pushes");
    check(q.front().getPath() == "a.txt", "Front element is a.txt");
    check(q.back().getPath() == "c.txt", "Back element is c.txt");

    // 3. تست Iterator (باید همه را به ترتیب بخواند و صف را خالی نکند)
    Queue::Iterator it = q.getIterator();
    string order = "";
    while (it.hasNext()) {
        order += it.getCurrent().getPath() + " ";
        it.next();
    }
    check(order == "a.txt b.txt c.txt ", "Iterator traverses in exact FIFO order");
    check(q.size() == 3, "Iterator does NOT remove elements from queue");

    // 4. تست چرخش آرایه (Wrap-around) و سپس Resize خودکار
    q.pop(); // حذف a.txt
    q.pop(); // حذف b.txt (الان فقط c.txt مانده)
    check(q.front().getPath() == "c.txt", "Front is c.txt after two pops");

    FileMeta f4("d.txt", 40, "444");
    FileMeta f5("e.txt", 50, "555");
    FileMeta f6("f.txt", 60, "666");

    q.push(f4); // چرخش به ابتدای آرایه
    q.push(f5);
    q.push(f6); // اینجا باید resize اجرا شود!

    check(q.size() == 4, "Size is 4 after wrap-around and resize");

    // چک کردن ترتیب صحیح بعد از resize
    Queue::Iterator it2 = q.getIterator();
    string orderAfterResize = "";
    while (it2.hasNext()) {
        orderAfterResize += it2.getCurrent().getPath() + " ";
        it2.next();
    }
    check(orderAfterResize == "c.txt d.txt e.txt f.txt ", "FIFO order preserved after wrap-around + resize");

    // 5. تست contains و updateOrPush
    check(q.contains("d.txt") == true, "contains() finds existing file");
    check(q.contains("z.txt") == false, "contains() returns false for missing file");

    FileMeta f4Updated("d.txt", 99, "999");
    q.updateOrPush(f4Updated);
    check(q.size() == 4, "updateOrPush does not duplicate existing file");

    // چک کردن اینکه d.txt واقعاً آپدیت شده باشد
    q.pop(); // حذف c.txt تا d.txt بیاید سر صف
    check(q.front().getSize() == 99 && q.front().getChecksum() == "999", "Existing file metadata was updated");

    // 6. تست popBack (برای undo روی add)
    check(q.popBack() == true, "popBack removes last added element (f.txt)");
    check(q.back().getPath() == "e.txt", "Back is now e.txt after popBack");
    check(q.size() == 2, "Size decreased to 2 after popBack");

    // 7. تست کپی عمیق (Deep Copy برای stash)
    Queue qCopy = q;
    qCopy.pop(); // تغییر در کپی نباید روی صف اصلی اثر بگذارد
    check(q.size() == 2 && qCopy.size() == 1, "Deep copy works independently");

    // 8. تست clear
    q.clear();
    check(q.empty() == true && q.size() == 0, "clear() empties the queue");

    cout << "--- Queue Tests Finished ---" << endl;
    return 0;
}