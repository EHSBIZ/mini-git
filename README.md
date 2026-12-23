# Mini-Git

پیاده‌سازی آموزشی یک سیستم کنترل نسخهٔ محلی با ++C و ساختارهای دادهٔ دست‌ساز. این پروژه برای تمرین صف، پشته، پیمایشگر، لیست پیوندی، مرتب‌سازی و serialization طراحی شده است.

## ساخت

نیازمندی: CMake نسخهٔ 3.16 یا بالاتر و کامپایلر سازگار با C++20.

```powershell
cmake -S . -B build
cmake --build build --config Release
```

اجرایی که CMake می‌سازد `MiniGit` نام دارد. از ریشهٔ مخزن، مسیر خروجی generator را به‌کار ببرید؛ برای نمونه:

```powershell
build\Release\MiniGit.exe init
```

در محیط‌هایی که خروجی در `build\MiniGit.exe` ساخته می‌شود، همان مسیر را به‌کار ببرید. فرمان‌ها باید از پوشهٔ پروژه اجرا شوند؛ مخزن داده در `.minigit` ساخته می‌شود.

## فرمان‌ها

```text
minigit init
minigit add <file>
minigit status
minigit commit -m "message"
minigit branch [name | --sort]
minigit checkout <branch|commit-id>
minigit log [--date-order]
minigit ls-files [--sort=size]
minigit undo
minigit stash [push|pop]
minigit merge <branch>
minigit gc
```

- `init` مخزن را مقداردهی می‌کند؛ بقیهٔ فرمان‌ها بدون مخزن خطا می‌دهند.
- `add` متادیتای فایل را در صف staging قرار می‌دهد و فایل‌های مطابق `.minigitignore` را رد می‌کند.
- `status` صف را با Iterator اختصاصی نمایش می‌دهد.
- `commit -m` فایل‌های stage‌شده را در object همان commit کپی می‌کند و صف را خالی می‌کند.
- `branch` نام شاخه‌ها را الفبایی چاپ می‌کند؛ با نام، شاخه‌ای از HEAD می‌سازد.
- `checkout` شاخه یا شناسهٔ commit را انتخاب، فایل‌های نسخهٔ مقصد را بازمی‌گرداند و فایل‌های tracked مختص نسخهٔ قبلی را حذف می‌کند.
- `log --date-order` تاریخچه را با Merge Sort برحسب زمان نزولی نمایش می‌دهد.
- `ls-files` نمای فایل‌های ثبت‌شده در تاریخچهٔ والدها را با فایل‌های stage‌شده ترکیب می‌کند؛ `--sort=size` از Counting Sort استفاده می‌کند.
- `undo` آخرین `add`، ساخت branch یا checkout را برمی‌گرداند و snapshot صف staging را هم بازیابی می‌کند.
- `stash` فایل‌های stage‌شده و تغییرکردهٔ tracked را همراه متادیتا روی پشته ذخیره می‌کند و working tree را به نسخهٔ ثبت‌شده برمی‌گرداند؛ `stash pop` آخرین snapshot را به فایل‌ها و staging بازمی‌گرداند.
- `merge` در حالت fast-forward نوک شاخه را جلو می‌برد؛ در حالت واگرا تغییرات متادیتای فایل را نسبت به جد مشترک مقایسه می‌کند، فایل‌های مستقل را جمع می‌کند و تغییر هم‌زمان متفاوت روی یک مسیر را به‌عنوان تعارض گزارش می‌دهد.
- `gc` commitهای غیرقابل‌دسترسی از HEAD شاخه‌ها و HEAD جداشده را حذف می‌کند.

## ساختار داده و الگوریتم‌ها

- `Queue`: آرایهٔ حلقوی پویا با FIFO و Iterator اختصاصی.
- `Stack<T>`: آرایهٔ پویا با LIFO برای stash، undo و پیمایش‌های داخلی.
- `CommitList`: گره‌های commit با parent و second-parent و لیست پیوندی شاخه‌ها.
- `Storage`: فایل‌های متنی برای HEAD، شاخه‌ها، صف‌ها و متادیتای commit؛ object فایل‌ها زیر `.minigit/objects/<id>` نگهداری می‌شوند.
- `IgnoreManager`: مرتب‌سازی Merge Sort و جست‌وجوی دودویی روی قوانین ignore.
- `Sorting`: Insertion Sort برای شاخه‌ها، Merge Sort برای تاریخچه و Counting Sort برای اندازهٔ فایل‌ها.

## قالب فایل commit

نسخهٔ فعلی متادیتای commit را با نشانگر `MINIGIT_COMMIT_V2` ذخیره می‌کند تا شناسهٔ هر دو والد پایدار بماند. خواندن قالب قدیمی تک‌والدی نیز پشتیبانی می‌شود. در بارگذاری، گره‌ها با شناسه بازسازی و اشاره‌گرها دوباره متصل می‌شوند.

## محدودیت‌های فعلی

- `undo` عملیات add، ساخت branch و checkout را ثبت می‌کند؛ commit و stash در undo history قرار نمی‌گیرند.
- stash فایل‌های untracked را فقط وقتی ذخیره می‌کند که stage شده باشند.
- Merge بر اساس اندازه و checksum متادیتای فایل سه‌طرفه را انجام می‌دهد؛ ادغام خط‌به‌خط محتوای یک فایل متنی و انتخاب تعاملی نسخهٔ تعارض‌دار پیاده‌سازی نشده است.
- فایل حذف‌شده از درخت کاری به‌صورت tombstone در تاریخچه ثبت نمی‌شود؛ بازسازی manifest، فایل‌های ثبت‌شده را روی هم اعمال می‌کند.
- checksum فعلی جمع بایت‌هاست و برای تشخیص مطمئن همهٔ تغییرات رمزنگارانه نیست.

## تست‌ها

هدف‌های `test_fs`، `test_queue`، `test_stack`، `test_storage`، `test_ignore`، `test_gc`، `test_merge` و `test_cli` در CMake تعریف شده‌اند. اجرای نمونه:

```powershell
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```
