//
// Created by Nikan on 12/15/2026.
//

#ifndef MINIGIT_FILESYSTEMUTILS_H
#define MINIGIT_FILESYSTEMUTILS_H
#include "FileMetaData.h"
#include <string>
using namespace std;


     bool repoExists();

     bool createRepo();

     bool fileExists(const string& path);

     long long getFileSize(const string& path);


     string calculateChecksum(const string& path);

    // getting a file by its name
     FileMeta getFileMeta(const string& path);


    bool createDirectory(const string& path);

    bool copyFile(const string& srcPath, const string& destPath);

    bool deleteFile(const string& path);

    string generateUniqueId();



#endif //MINIGIT_FILESYSTEMUTILS_H