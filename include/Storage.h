//
// Created by Nikan on 12/21/2026.
//

#ifndef MINIGIT_STORAGE_H
#define MINIGIT_STORAGE_H

#include "Queue.h"
#include "Stack.h"
#include <string>
#include <fstream>
#include "Types.hpp"

using namespace std;


struct BranchData {
    string name;
    int headCommitId;

    BranchData() {
        name = "";
        headCommitId = -1;
    }

    BranchData(const string& branchName, int commitId) {
        name = branchName;
        headCommitId = commitId;
    }
};



class Storage {

    string repoDir; // (.minigit)

    // methods for reading and writing a Queue in a file
    void writeQueue(ofstream& out, const Queue& q) const;
    bool readQueue(ifstream& in, Queue& q) const;

    //  Mark phase: Traversing backwards from a commit and marking all its parents
    // used for gc
    void markReachableFrom(int startCommitId, bool* reachable, int maxId) const;


    static const int MAX_DELTA_CHAIN = 5;

    static bool readFileBytes(const string& filePath, string& outContent);
    static bool writeFileBytes(const string& filePath, const string& content);
    bool objectMatchesChecksum(int commitId, const string& relPath, const string& expectedChecksum) const;
    int findParentWithFile(int commitId, const string& relPath) const;
    bool readObjectContent(int startCommitId, const string& relPath, string& outContent, int& outDepth) const;



    public:

    Storage(const string& repositoryDir = ".minigit");

    bool initStorage() const;

    // saving and loading Queue<string>
    bool saveQueue(const Queue& q, const string& fileName = "staging.txt") const;
    bool loadQueue(Queue& q, const string& fileName = "staging.txt") const;

    //  saving and loading Stack<string>   (Undo Stack)
    bool saveStringStack(const Stack<string>& s, const string& fileName = "undo.txt") const;
    bool loadStringStack(Stack<string>& s, const string& fileName = "undo.txt") const;

    // saving and loading Stack<Queue>
    bool saveQueueStack(const Stack<Queue>& s, const string& fileName = "stash.txt") const;
    bool loadQueueStack(Stack<Queue>& s, const string& fileName = "stash.txt") const;


    // saving and loading commits with unique ID (CommitNode + files)
    bool saveCommitNode(const CommitNode& node, const Queue& files) const;
    bool loadCommitNode(int commitId, CommitNode& outNode, Queue& outFiles) const;

    // saving a restoring commit files
    bool saveCommitFiles(int commitId, const Queue& files) const;
    bool restoreCommitFiles(int commitId, const Queue& files) const;

    // saving and loading -head- and -nextId-
    bool saveHead(const string& currentBranch, bool isDetached, int headCommitId, int nextId) const;
    bool loadHead(string& currentBranch, bool& isDetached, int& headCommitId, int& nextId) const;


    // saving and loading Branch Lists
    bool saveBranches(const Stack<BranchData>& branches, const string& fileName = "branches.txt") const;
    bool loadBranches(Stack<BranchData>& branches, const string& fileName = "branches.txt") const;

    // check commit if exists and deleting
    bool commitExists(int commitId) const;
    bool deleteCommit(int commitId) const;


    // running Garbage Collection (Mark & Sweep) and returning number of commits deleted
    //gc
    int runGarbageCollection() const;

};




#endif // MINIGIT_STORAGE_H