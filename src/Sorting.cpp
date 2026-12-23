#include "../include/Sorting.hpp"

namespace Sorting {
    void sortBranchesAlpha(std::string* names, std::size_t count) {
        if (names == nullptr || count < 2) return;

        for (std::size_t i = 1; i < count; ++i) {
            std::string key = names[i];
            std::size_t j = i;

            while (j > 0 && names[j - 1] > key) {
                names[j] = names[j - 1];
                --j;
            }
            
            names[j] = key;
        }
    }

    namespace {
        bool shouldComeBefore(const CommitNode* a, const CommitNode* b, bool descending) {
            if (a == nullptr) return false;
            if (b == nullptr) return true;

            if (a->timestamp == b->timestamp)
                return descending ? (a->id > b->id) : (a->id < b->id);
            
            return descending ? (a->timestamp > b->timestamp) : (a->timestamp < b->timestamp);
        }

        void mergeCommits(CommitNode** arr, CommitNode** temp, std::size_t left, std::size_t mid, std::size_t right, bool descending) {
            std::size_t i = left;
            std::size_t j = mid + 1;
            std::size_t k = left;

            while (i <= mid && j <= right) {
                if (shouldComeBefore(arr[i], arr[j], descending)) 
                    temp[k++] = arr[i++];

                else
                    temp[k++] = arr[j++];
            }

            while (i <= mid) temp[k++] = arr[i++];
            while (j <= right) temp[k++] = arr[j++];

            for (std::size_t idx = left; idx <= right; ++idx)
                arr[idx] = temp[idx];
        }

        void mergeSortCommitsRec(CommitNode** arr, CommitNode** temp, std::size_t left, std::size_t right, bool descending) {
            if (left >= right) return;
            std::size_t mid = left + (right - left) / 2;
            mergeSortCommitsRec(arr, temp, left, mid, descending);
            mergeSortCommitsRec(arr, temp, mid + 1, right, descending);
            mergeCommits(arr, temp, left, mid, right, descending);
        }
    }

    void sortCommitsByTime(CommitNode** commits, std::size_t count, bool descending) {
        if (commits == nullptr || count < 2) return;
        CommitNode** temp = new CommitNode*[count];
        mergeSortCommitsRec(commits, temp, 0, count - 1, descending);
        delete[] temp;
    }

    void sortFilesBySize(FileMeta* files, std::size_t count, bool descending) {
        if (files == nullptr || count < 2) return;

        long long minSize = files[0].getSize();
        long long maxSize = files[0].getSize();
        for (std::size_t i = 1; i < count; ++i) {
            long long s = files[i].getSize();
            if (s < minSize) minSize = s;
            if (s > maxSize) maxSize = s;
        }

        if (minSize < 0) {
            // fallback ایمن با Insertion Sort اگر حجم منفی/نامعتبر بود

            for (std::size_t i = 1; i < count; ++i) {
                FileMeta key = files[i];
                std::size_t j = i;

                while (j > 0 && (descending ? (files[j - 1].getSize() < key.getSize())
                                        : (files[j - 1].getSize() > key.getSize()))) {
                    files[j] = files[j - 1];
                    --j;
                }

                files[j] = key;
            }

            return;
        }

        const std::size_t range = static_cast<std::size_t>(maxSize - minSize + 1);
        if (range > 10000000ULL) {
            // جلوگیری از مصرف حافظه بیش از حد در بازه‌های بسیار بزرگ
            for (std::size_t i = 1; i < count; ++i) {
                FileMeta key = files[i];
                std::size_t j = i;

                while (j > 0 && (descending ? (files[j - 1].getSize() < key.getSize())
                                        : (files[j - 1].getSize() > key.getSize()))) {
                    files[j] = files[j - 1];
                    --j;
                }

                files[j] = key;
            }

            return;
        }

        std::size_t* counts = new std::size_t[range];
        for (std::size_t i = 0; i < range; ++i) counts[i] = 0;

        for (std::size_t i = 0; i < count; ++i) {
            std::size_t idx = static_cast<std::size_t>(files[i].getSize() - minSize);
            ++counts[idx];
        }

        if (!descending)
            for (std::size_t i = 1; i < range; ++i) counts[i] += counts[i - 1];
        else
            for (std::size_t i = range - 1; i > 0; --i) counts[i - 1] += counts[i];

        FileMeta* output = new FileMeta[count];
        
        for (std::size_t i = count; i > 0; --i) {
            const FileMeta& item = files[i - 1];
            std::size_t idx = static_cast<std::size_t>(item.getSize() - minSize);
            std::size_t pos = --counts[idx];
            output[pos] = item;
        }

        for (std::size_t i = 0; i < count; ++i)
            files[i] = output[i];

        delete[] output;
        delete[] counts;
    }

} // namespace Sorting