//
// Created by Nikan on 12/24/2026.
//

#ifndef MINIGIT_DELTAENGINE_H
#define MINIGIT_DELTAENGINE_H

#include <string>

using namespace std;

namespace  DeltaEngine {
    // Calculating the delta based on the common prefix and suffix between the old and new files.
    string computeDelta(const string& oldContent, const string& newContent);

    // Rebuilding a new file from the base and delta files
    bool applyDelta(const string& baseContent, const string& deltaData, string& outNewContent);
};

#endif // MINIGIT_DELTAENGINE_H