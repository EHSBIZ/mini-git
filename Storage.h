//
// Created by Nikan on 12/21/2026.
//

#ifndef MINIGIT_STORAGE_H
#define MINIGIT_STORAGE_H

#include "Queue.h"
#include "Stack.h"
#include <string>
#include <fstream>
#include <Types.h>

using namespace std;

class Storage {

    string repoDir; // (.minigit)

    // methods for reading and writing a Queue in a file
    void writeQueue(ofstream& out, const Queue& q) const;
    bool readQueue(ifstream& in, Queue& q) const;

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

};




#endif // MINIGIT_STORAGE_H