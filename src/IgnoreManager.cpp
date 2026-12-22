//
// Created by Nikan on 12/22/2026.
//
#include "../include/IgnoreManager.h"
#include <fstream>

IgnoreManager::IgnoreManager() {
    capacity = 8;
    count = 0;
    rules = new string[capacity];
}

IgnoreManager::IgnoreManager(const IgnoreManager& other) {
    capacity = other.capacity;
    count = other.count;
    rules = new string[capacity];
    for (int i = 0; i < count; i++) {
        rules[i] = other.rules[i];
    }
}

IgnoreManager& IgnoreManager::operator=(const IgnoreManager& other) {
    if (this == &other) {
        return *this;
    }

    delete[] rules;
    capacity = other.capacity;
    count = other.count;
    rules = new string[capacity];
    for (int i = 0; i < count; i++) {
        rules[i] = other.rules[i];
    }
    return *this;
}

IgnoreManager::~IgnoreManager() {
    delete[] rules;
}

void IgnoreManager::resize() {
    int newCapacity = capacity * 2;
    string* newRules = new string[newCapacity];
    for (int i = 0; i < count; i++) {
        newRules[i] = rules[i];
    }
    delete[] rules;
    rules = newRules;
    capacity = newCapacity;
}

void IgnoreManager::appendRule(const string& rule) {
    if (count == capacity) {
        resize();
    }
    rules[count++] = rule;
}

string IgnoreManager::trim(const string& str) {
    size_t start = 0;
    while (start < str.length() &&
           (str[start] == ' ' || str[start] == '\t' || str[start] == '\r' || str[start] == '\n')) {
        start++;
    }

    size_t end = str.length();
    while (end > start &&
           (str[end - 1] == ' ' || str[end - 1] == '\t' || str[end - 1] == '\r' || str[end - 1] == '\n')) {
        end--;
    }

    return str.substr(start, end - start);
}

string IgnoreManager::normalizePath(const string& path) {
    string result = path;
    for (size_t i = 0; i < result.length(); i++) {
        if (result[i] == '\\') {
            result[i] = '/';
        }
    }
    while (result.length() >= 2 && result[0] == '.' && result[1] == '/') {
        result = result.substr(2);
    }
    return result;
}

void IgnoreManager::merge(int left, int mid, int right) {
    int n1 = mid - left + 1;
    int n2 = right - mid;

    string* leftArr = new string[n1];
    string* rightArr = new string[n2];

    for (int i = 0; i < n1; i++) {
        leftArr[i] = rules[left + i];
    }
    for (int j = 0; j < n2; j++) {
        rightArr[j] = rules[mid + 1 + j];
    }

    int i = 0, j = 0, k = left;
    while (i < n1 && j < n2) {
        if (leftArr[i] <= rightArr[j]) {
            rules[k++] = leftArr[i++];
        } else {
            rules[k++] = rightArr[j++];
        }
    }

    while (i < n1) {
        rules[k++] = leftArr[i++];
    }
    while (j < n2) {
        rules[k++] = rightArr[j++];
    }

    delete[] leftArr;
    delete[] rightArr;
}

void IgnoreManager::mergeSort(int left, int right) {
    if (left >= right) {
        return;
    }
    int mid = left + (right - left) / 2;
    mergeSort(left, mid);
    mergeSort(mid + 1, right);
    merge(left, mid, right);
}

bool IgnoreManager::binarySearch(const string& target) const {
    int left = 0;
    int right = count - 1;

    while (left <= right) {
        int mid = left + (right - left) / 2;
        if (rules[mid] == target) {
            return true;
        } if (rules[mid] < target) {
            left = mid + 1;
        } else {
            right = mid - 1;
        }
    }
    return false;
}

bool IgnoreManager::loadFromFile(const string& ignoreFilePath) {
    clear();
    ifstream in(ignoreFilePath);
    if (!in.is_open()) {
        return false;
    }

    string line;
    while (getline(in, line)) {
        string cleaned = trim(line);
        // ignoring empty lines and comments...
        if (cleaned.empty() || cleaned[0] == '#') {
            continue;
        }
        cleaned = normalizePath(cleaned);
        appendRule(cleaned);
    }

    if (count > 1) {
        mergeSort(0, count - 1);
    }

    return true;
}

bool IgnoreManager::isIgnored(const string& filePath) const {
    if (count == 0) {
        return false;
    }

    string path = normalizePath(trim(filePath));
    if (path.empty()) {
        return false;
    }

    while (path.length() > 1 && path.back() == '/') {
        path.pop_back();
    }

    //==============================================
    // CHECKING FULL PATH
    //==============================================
    if (binarySearch(path) || binarySearch(path + "/")) {
        return true;
    }


    //==============================================================
    // 2. CHECKING DIRECTORIES IN PATH (ex. "build/debug/app.o")
    //==============================================================
    size_t segmentStart = 0;
    for (size_t i = 0; i < path.length(); i++) {
        if (path[i] == '/') {
            string prefix = path.substr(0, i);
            string segment = path.substr(segmentStart, i - segmentStart);

            if (binarySearch(prefix) || binarySearch(prefix + "/") ||
                binarySearch(segment) || binarySearch(segment + "/")) {
                return true;
            }
            segmentStart = i + 1;
        }
    }
    //==============================================
    // 3. CHECKING THE EXACT NAME OF THE FILE
    //==============================================
    string fileName = (segmentStart > 0) ? path.substr(segmentStart) : path;
    if (fileName != path && binarySearch(fileName)) {
        return true;
    }

    // 4. CHECKING FILE POSTFIX (ex. "*.exe")
    size_t dotPos = fileName.rfind('.');
    if (dotPos != string::npos && dotPos > 0) {
        string extPattern = "*" + fileName.substr(dotPos);
        if (binarySearch(extPattern)) {
            return true;
        }
    }

    return false;
}

void IgnoreManager::clear() {
    count = 0;
}

int IgnoreManager::size() const {
    return count;
}

bool IgnoreManager::isEmpty() const {
    return count == 0;
}