//
// Created by Nikan on 12/15/2026.
//
#include "../include/Queue.h"

// ==========================================
// 1. implementing Iterator class...
// ==========================================

Queue::Iterator::Iterator(const Queue* queuePtr) {
    q = queuePtr;
    traversed = 0;
    // اولین عنصر همیشه یک خانه بعد از frontIdx است
    index = (q->frontIdx + 1) % q->capacity;
}

bool Queue::Iterator::hasNext() const {
    return traversed < q->count;
}

FileMeta Queue::Iterator::getCurrent() const {
    if (!hasNext()) {
        return FileMeta();
    }
    return q->arr[index];
}

void Queue::Iterator::next() {
    if (hasNext()) {
        index = (index + 1) % q->capacity;
        traversed++;
    }
}

// ==========================================
// 2. constructor and deconstructor for Queue...
// ==========================================

Queue::Queue(int initialCapacity) {
    // min capacity is 2     need extra place for frontIdx
    if (initialCapacity < 2) {
        initialCapacity = 2;
    }
    capacity = initialCapacity;
    arr = new FileMeta[capacity];
    frontIdx = 0;
    rearIdx = 0;
    count = 0;
}

Queue::Queue(const Queue& other) {
    capacity = other.capacity;
    frontIdx = other.frontIdx;
    rearIdx = other.rearIdx;
    count = other.count;

    arr = new FileMeta[capacity];
    for (int i = 0; i < capacity; i++) {
        arr[i] = other.arr[i];
    }
}

Queue& Queue::operator=(const Queue& other) {
    if (this == &other) {
        return *this; // not to copy an object on itself
    }

    delete[] arr; // deleting last arr

    capacity = other.capacity;
    frontIdx = other.frontIdx;
    rearIdx = other.rearIdx;
    count = other.count;

    arr = new FileMeta[capacity];
    for (int i = 0; i < capacity; i++) {
        arr[i] = other.arr[i];
    }

    return *this;
}

Queue::~Queue() {
    delete[] arr;
}

// ==========================================
// 3. (Resize)
// ==========================================

void Queue::resize() {
    int newCapacity = capacity * 2;
    FileMeta* newArr = new FileMeta[newCapacity];

    // moving elements in FIFO order form old queue to the new one (begins in index 1)
    for (int i = 0; i < count; i++) {
        int oldPos = (frontIdx + 1 + i) % capacity;
        newArr[i + 1] = arr[oldPos];
    }

    delete[] arr;
    arr = newArr;
    capacity = newCapacity;
    frontIdx = 0;
    rearIdx = count;
}

// ==========================================
// 4.  Queue ADT operations...
// ==========================================

bool Queue::empty() const {
    return (frontIdx == rearIdx); // معادل count == 0
}

int Queue::size() const {
    return count;
}

FileMeta Queue::front() const {
    if (empty()) {
        return FileMeta();
    }
    int firstPos = (frontIdx + 1) % capacity;
    return arr[firstPos];
}

FileMeta Queue::back() const {
    if (empty()) {
        return FileMeta();
    }
    return arr[rearIdx];
}

void Queue::push(const FileMeta& item) {
    // resizing the arr if frontIdx met rearIdx
    if ((rearIdx + 1) % capacity == frontIdx) {
        resize();
    }

    rearIdx = (rearIdx + 1) % capacity;
    arr[rearIdx] = item;
    count++;
}

void Queue::pop() {
    if (empty()) {
        return;
    }

    frontIdx = (frontIdx + 1) % capacity;
    arr[frontIdx] = FileMeta();
    count--;
}

// ==========================================
// 5. Other methods used for Mini-Git
// ==========================================

void Queue::clear() {
    frontIdx = 0;
    rearIdx = 0;
    count = 0;
}

bool Queue::contains(const string& path) const {
    for (int i = 0; i < count; i++) {
        int pos = (frontIdx + 1 + i) % capacity;
        if (arr[pos].getPath() == path) {
            return true;
        }
    }
    return false;
}

void Queue::updateOrPush(const FileMeta& item) {
    for (int i = 0; i < count; i++) {
        int pos = (frontIdx + 1 + i) % capacity;
        if (arr[pos].getPath() == item.getPath()) {
            arr[pos] = item; // file already exists   updating the file...
            return;
        }
    }
    push(item); // file is new    adding a new file
}

bool Queue::popBack() {
    if (empty()) {
        return false;
    }
    arr[rearIdx] = FileMeta();
    rearIdx = (rearIdx - 1 + capacity) % capacity;
    count--;
    return true;
}

bool Queue::removePath(const string& path) {
    Queue kept;
    bool removed = false;
    while (!empty()) {
        FileMeta item = front();
        pop();
        if (!removed && item.getPath() == path) removed = true;
        else kept.push(item);
    }
    *this = kept;
    return removed;
}

Queue::Iterator Queue::getIterator() const {
    return Iterator(this);
}
