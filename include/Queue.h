//
// Created by Nikan on 12/15/2026.
//

#ifndef MINIGIT_QUEUE_H
#define MINIGIT_QUEUE_H

#include "FileMetaData.h"
#include <string>
using namespace std;

class Queue {


    FileMeta* arr;   // آرایه پویا برای نگهداری عناصر صف
    int capacity;    // ظرفیت فعلی آرایه
    int frontIdx;    // یک خانه قبل از اولین عنصر (مطابق جزوه)
    int rearIdx;     // موقعیت آخرین عنصر (مطابق جزوه)
    int count;       // تعداد عناصر فعلی صف

    // دو برابر کردن اندازه آرایه وقتی صف در آستانه پر شدن است
    void resize();

    public:
    // --- الگوی پیمایشگر اختصاصی (برای minigit status و ذخیره روی دیسک) ---
    class Iterator {

        const Queue* q;  // اشاره به صفی که در حال پیمایش آن هستیم
        int index;       // اندیس فعلی در آرایه چرخشی
        int traversed;   // تعداد عناصری که تا الان پیمایش شده‌اند

        public:
        Iterator(const Queue* queuePtr);

        bool hasNext() const;        // آیا هنوز عنصری باقی مانده؟
        FileMeta getCurrent() const; // گرفتن عنصر فعلی بدون حذف از صف
        void next();                 // رفتن به عنصر بعدی
    };

    // --- سازنده، مخرب و کپی عمیق (برای مدیریت حافظه آرایه پویا) ---
    Queue(int initialCapacity = 4);
    Queue(const Queue& other);
    Queue& operator=(const Queue& other);
    ~Queue();

    // --- عملیات استاندارد ADT صف (مطابق جزوه) ---
    bool empty() const;
    int size() const;
    FileMeta front() const;
    FileMeta back() const;
    void push(const FileMeta& item);
    void pop();

    // --- متدهای کمکی مورد نیاز پروژه Mini-Git ---
    void clear();                                // خالی کردن صف بعد از commit
    bool contains(const string& path) const;     // بررسی تکراری بودن فایل در صف
    void updateOrPush(const FileMeta& item);     // اگر فایل بود آپدیت کن، وگرنه push کن
    bool popBack();                              // حذف آخرین عنصر (برای undo روی add)
    bool removePath(const string& path);

    // ساخت پیمایشگر از ابتدای صف
    Iterator getIterator() const;
};

#endif //MINIGIT_QUEUE_H
