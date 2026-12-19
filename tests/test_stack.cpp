//
// Created by Nikan on 12/19/2026.
//
#include "Stack.h"
#include "Queue.h"
#include <iostream>
#include <string>

using namespace std;

void check(bool condition, const string& testName) {
    if (condition) {
        cout << "[PASS] " << testName << endl;
    } else {
        cout << "[FAIL] " << testName << endl;
    }
}

int main() {
    cout << "--- Running Stack Tests ---" << endl;

    // 1. تست حالت اولیه (پشته خالی)
    Stack<int> s(2); // ظرفیت اولیه کوچک برای تست resize
    check(s.isEmpty() == true, "Stack is empty initially");
    check(s.size() == 0, "Initial size is 0");
    s.pop(); // نباید کرش کند
    check(s.isEmpty() == true, "Pop on empty stack does not crash");
    check(s.top() == 0, "Top on empty int stack returns default 0");

    // 2. تست push، top و خاصیت LIFO + افزایش ظرفیت خودکار (Resize)
    s.push(10);
    s.push(20);
    s.push(30); // اینجا باید resize اجرا شود
    s.push(40);

    check(s.isEmpty() == false, "Stack is not empty after pushes");
    check(s.size() == 4, "Size is 4 after pushes and resize");
    check(s.top() == 40, "Top element is 40 (LIFO)");

    s.pop();
    check(s.top() == 30 && s.size() == 3, "After pop, top is 30 and size is 3");
    s.pop();
    check(s.top() == 20 && s.size() == 2, "After second pop, top is 20");
    s.pop();
    s.pop();
    check(s.isEmpty() == true && s.size() == 0, "Stack becomes empty after popping all elements");

    // 3. تست با نوع string و کپی عمیق (Deep Copy)
    Stack<string> undoStack;
    undoStack.push("add a.txt");
    undoStack.push("add b.txt");

    Stack<string> copyStack = undoStack;
    copyStack.pop();
    check(undoStack.size() == 2 && copyStack.size() == 1, "Copy constructor creates independent stack");
    check(undoStack.top() == "add b.txt" && copyStack.top() == "add a.txt", "Original stack unaffected by copy pop");

    Stack<string> assignedStack;
    assignedStack = undoStack;
    assignedStack.push("commit 1");
    check(undoStack.size() == 2 && assignedStack.size() == 3, "Assignment operator creates independent stack");

    // 4. تست یکپارچه با Queue (شبیه‌سازی واقعی minigit stash)
    Queue staging1;
    staging1.push(FileMeta("main.cpp", 120, "1001"));
    staging1.push(FileMeta("Queue.h", 250, "1002"));

    Queue staging2;
    staging2.push(FileMeta("Stack.h", 300, "2001"));

    Stack<Queue> stashStack;
    stashStack.push(staging1);
    stashStack.push(staging2);

    check(stashStack.size() == 2, "Stash stack holds 2 Queue snapshots");

    Queue restoredLatest = stashStack.top();
    stashStack.pop();
    check(restoredLatest.size() == 1 && restoredLatest.front().getPath() == "Stack.h",
          "Latest stashed Queue restored correctly");

    Queue restoredFirst = stashStack.top();
    stashStack.pop();
    check(restoredFirst.size() == 2 && restoredFirst.front().getPath() == "main.cpp" &&
          restoredFirst.back().getPath() == "Queue.h",
          "First stashed Queue restored intact");

    // 5. تست clear و استفاده مجدد بعد از آن
    undoStack.clear();
    check(undoStack.isEmpty() == true && undoStack.size() == 0, "clear() empties the stack");
    undoStack.push("fresh action");
    check(undoStack.size() == 1 && undoStack.top() == "fresh action", "Stack works normally after clear()");

    cout << "--- Stack Tests Finished ---" << endl;
    return 0;
}