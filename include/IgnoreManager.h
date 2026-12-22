//
// Created by Nikan on 12/22/2026.
//

#ifndef MINIGIT_IGNOREMANAGER_H
#define MINIGIT_IGNOREMANAGER_H

#include <string>

using namespace std;

class IgnoreManager {


    string* rules;
    int count;
    int capacity;

    void resize();
    void appendRule(const string& rule);

    // Merge sort ( nlog(n) )
    void merge(int left, int mid, int right);
    void mergeSort(int left, int right);

    // Binary search ( log(n) )
    bool binarySearch(const string& target) const;

    // methods to correct the -path- form
    static string trim(const string& str);
    static string normalizePath(const string& path);

public:
    IgnoreManager();
    IgnoreManager(const IgnoreManager& other);
    IgnoreManager& operator=(const IgnoreManager& other);
    ~IgnoreManager();

    // reading rules from file and sorting them
    bool loadFromFile(const string& ignoreFilePath = ".minigitignore");

    // decide weather a file should be ignored or not
    bool isIgnored(const string& filePath) const;

    void clear();
    int size() const;
    bool isEmpty() const;
};

#endif // MINIGIT_IGNOREMANAGER_H