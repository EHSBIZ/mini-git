//
// Created by Nikan on 12/19/2026.
//

#ifndef MINIGIT_STACK_H
#define MINIGIT_STACK_H

template <typename T>
class Stack {
    T* arr;
    int capacity;
    int topIdx;   // -1 if empty

    void resize() {
        int newCapacity = capacity * 2;
        T* newArr = new T[newCapacity];

        for (int i = 0; i <= topIdx; i++) {
            newArr[i] = arr[i];
        }

        delete[] arr;
        arr = newArr;
        capacity = newCapacity;
    }

    public:
    //===================================
    // default constructor and copy constructor
    //===================================
    Stack(int initialCapacity = 4) {
        if (initialCapacity < 1) {
            initialCapacity = 4;
        }
        capacity = initialCapacity;
        arr = new T[capacity];
        topIdx = -1;
    }

    Stack(const Stack& other) {
        capacity = other.capacity;
        topIdx = other.topIdx;
        arr = new T[capacity];
        for (int i = 0; i <= topIdx; i++) {
            arr[i] = other.arr[i];
        }
    }

    Stack& operator=(const Stack& other) {
        if (this == &other) {
            return *this;
        }

        delete[] arr;

        capacity = other.capacity;
        topIdx = other.topIdx;
        arr = new T[capacity];
        for (int i = 0; i <= topIdx; i++) {
            arr[i] = other.arr[i];
        }

        return *this;
    }

    ~Stack() {
        delete[] arr;
    }

    // ===================================
    // Stack ADT operations...
    //====================================

    bool isEmpty() const {
        return topIdx == -1;
    }

    int size() const {
        return topIdx + 1;
    }

    void push(const T& item) {
        // resizing if stack was going to be full
        if (topIdx + 1 == capacity) {
            resize();
        }
        topIdx++;
        arr[topIdx] = item;
    }

    void pop() {
        if (isEmpty()) {
            return;
        }
        arr[topIdx] = T(); // erasing item from arr
        topIdx--;
    }

    T top() const {
        if (isEmpty()) {
            return T();
        }
        return arr[topIdx];
    }

    // ===============================
    // Other methods used in minigit
    //================================
    void clear() {
        for (int i = 0; i <= topIdx; i++) {
            arr[i] = T();
        }
        topIdx = -1;
    }
};

#endif //MINIGIT_STACK_H