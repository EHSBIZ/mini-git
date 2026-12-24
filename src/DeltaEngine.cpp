//
// Created by Nikan on 12/24/2026.
//

#include "DeltaEngine.h"
#include <sstream> // istringstream , ostringstream

string DeltaEngine::computeDelta(const string& oldContent, const string& newContent) {
    size_t oldLen = oldContent.size();
    size_t newLen = newContent.size();

    // 1. finding the common part at the beginning
    size_t prefixLen = 0;
    while (prefixLen < oldLen && prefixLen < newLen &&
           oldContent[prefixLen] == newContent[prefixLen]) {
        prefixLen++;
           }

    // 2. finding the common part at the end
    size_t suffixLen = 0;
    while (suffixLen < (oldLen - prefixLen) &&
           suffixLen < (newLen - prefixLen) &&
           oldContent[oldLen - 1 - suffixLen] == newContent[newLen - 1 - suffixLen]) {
        suffixLen++;
           }

    // 3.  cutting the part that changed...
    string middle = newContent.substr(prefixLen, newLen - prefixLen - suffixLen);

    return to_string(prefixLen) + " " + to_string(suffixLen) + "\n" + middle;
}

bool DeltaEngine::applyDelta(const string& baseContent, const string& deltaData, string& outNewContent) {
    size_t nlPos = deltaData.find('\n');
    if (nlPos == string::npos) {
        return false;
    }

    istringstream header(deltaData.substr(0, nlPos));
    size_t prefixLen = 0;
    size_t suffixLen = 0;
    if (!(header >> prefixLen >> suffixLen)) {
        return false;
    }

    if (prefixLen > baseContent.size() || suffixLen > baseContent.size() - prefixLen) {
        return false;
    }

    string middle = deltaData.substr(nlPos + 1);
    string prefix = baseContent.substr(0, prefixLen);
    string suffix = baseContent.substr(baseContent.size() - suffixLen);

    outNewContent = prefix + middle + suffix;
    return true;
}