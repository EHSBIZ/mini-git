//
// Created by Nikan on 12/15/2026.
//

#ifndef MINIGIT_FILEMETADATA_H
#define MINIGIT_FILEMETADATA_H

#include <string>
using namespace std;

class FileMeta {

    string path;       // نام یا مسیر فایل
    long long size;    // حجم فایل به بایت
    string checksum;   // چک‌سام (اثر انگشت محتوای فایل)

    public:
    // سازنده پیش‌فرض
    FileMeta();

    // سازنده پارامتردار
    FileMeta(string filePath, long long fileSize, string fileChecksum);

    // توابع دریافت مقادیر (Getters)
    string getPath() const;
    long long getSize() const;
    string getChecksum() const;

    // توابع تغییر مقادیر (Setters)
    void setPath(string path);
    void setSize(long long size);
    void setChecksum(string checksum);

    // مقایسه دو فایل (برای چک کردن تکراری بودن در صف)
    bool operator==(const FileMeta& other) const;
};
#endif //MINIGIT_FILEMETADATA_H