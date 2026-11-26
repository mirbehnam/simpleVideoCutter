# تکنولوژی‌ها و معماری فنی Simple Video Cutter

این سند جزئیات فنی، کتابخانه‌ها، استانداردها و ابزارهای استفاده‌شده در پروژه را شرح می‌دهد.

---

## ۱. هسته نیتیو و کامپایلر (C++20 / MSVC)
- **زبان:** Modern C++ (`C++20`) با کتابخانه استاندارد (`std::filesystem`, `std::thread`, `std::mutex`, `std::atomic`, `std::regex`).
- **کامپایلر و ابزارهای بیلد:** Microsoft Visual C++ (`cl.exe` x64) و Resource Compiler (`rc.exe`).
- **فلگ‌های کامپایل:** `/std:c++20 /EHsc /O2 /W3 /DUNICODE /D_UNICODE` و لینک با `/SUBSYSTEM:WINDOWS` (اجرای بدون پنجره کنسول).

---

## ۲. رابط ویندوز و موتور رندر (Win32 API + WebView2)
- **Win32 API & DWM:**
  - ایجاد پنجره با `CreateWindowExW` و پشتیبانی از درگ نیتیو فایل (`WM_DROPFILES`).
  - اعمال تم تیره نیتیو ویندوز ۱۱ با `DwmSetWindowAttribute` (`DWMWA_USE_IMMERSIVE_DARK_MODE`).
  - استفاده از دیالوگ‌های استاندارد COM ویندوز (`IFileOpenDialog` و `IFileSaveDialog`).
  - مدیریت فرایندهای پس‌زمینه با `CreateProcessW`، پرچم `CREATE_NO_WINDOW` و پایپ‌های I/O (`CreatePipe`).
- **Microsoft Edge WebView2 SDK:**
  - رندر رابط کاربری بر پایه Chromium با شتاب سخت‌افزاری DirectX.
  - ارتباط دوطرفه JSON از طریق `WebMessageReceived` و `PostWebMessageAsJson`.
  - صف پیام Thread-Safe با `PostMessageW(WM_APP_DISPATCH_JSON)` جهت تضمین اجرای تمام فراخوانی‌های COM/WebView2 روی ترد UI.

---

## ۳. پردازش مالتی‌مدیا (FFmpeg & FFprobe)
- **برش دقیق ویدیو (MP4):**
  ```text
  ffmpeg -i <input> -ss <start> -t <duration> -c:v libx264 -crf <16|18|22> -preset ultrafast [-c:a copy | -c:a aac -b:a 192k | -an] -avoid_negative_ts make_zero -y <output>
  ```
- **پشتیبانی از WebM دستی:** `libvpx` + `libopus` هنگام انتخاب پسوند `.webm`.
- **استخراج صدا (MP3):** `-vn -c:a libmp3lame -q:a 2`.
- **تبدیل به GIF:** فیلتر دو مرحله‌ای `palettegen` و `paletteuse` با `lanczos`.
- **ادغام چند بخش (Merge):** برش موقت بخش‌ها در `%TEMP%\SimpleVideoCutter_merge` و اتصال با `-f concat -safe 0 -c copy`.
- **ذخیره فریم (PNG):** `-ss <time> -i <input> -frames:v 1 -q:v 2`.
- **استخراج متادیتا:** `ffprobe -v quiet -print_format json -show_format -show_streams`.

---

## ۴. لایه رابط کاربری (Frontend)
- **HTML5 / CSS3 / Vanilla ES6+ JavaScript:** بدون وابستگی به فریم‌ورک‌های سنگین، با سرعت لود آنی.
- **Canvas API:** استخراج همگام ۱۶ تصویر بندانگشتی تایم‌لاین (`Filmstrip`) و رندر زنده کادر پیش‌نمایش شناور روی هندلرها.
- **LocalStorage:** نگهداری لیست فایل‌های اخیر (`svc_recent_files_v1`).

---

## ۵. یکپارچه‌سازی ویندوز و بسته‌بندی (Setup)
- **ثبت رجیستری ویندوز ۱۰/۱۱ (`HKCU`):** ثبت استاندارد در `Applications\SimpleVideoCutter.exe`، `RegisteredApplications`، `Capabilities\FileAssociations`، `OpenWithProgids`، `OpenWithList` و `SystemFileAssociations\video\shell\VideoCutter` همراه با `SHChangeNotify`.
- **نصاب Inno Setup 7:** فشرده‌سازی LZMA2، نصب بدون نیاز به دسترسی Admin (`PrivilegesRequired=lowest`)، ساخت میانبرها و حذف کامل کلیدهای رجیستری هنگام Uninstall.
- **مجوز:** GNU General Public License v3.0 (`GPL-3.0`).
