#pragma once
#include "Types.hpp"
#include "FileMetaData.h"
#include <string>
#include <cstddef>

namespace Sorting {
    void sortBranchesAlpha(std::string* names, std::size_t count);
    void sortCommitsByTime(CommitNode** commits, std::size_t count, bool descending = true);
    void sortFilesBySize(FileMeta* files, std::size_t count, bool descending = false);
}