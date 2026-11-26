# مراحل پیاده‌سازی و تکامل معماری Simple Video Cutter

این سند گام‌های طراحی، توسعه، رفع چالش‌های فنی و تکامل نرم‌افزار را از ابتدا تا نسخه نهایی **Pro Studio** مستند می‌کند.

---

## گام ۱: تحلیل نیازمندی‌ها و طراحی معماری
- انتخاب معماری ترکیبی **Native Win32 C++20 + Microsoft Edge WebView2** برای دستیابی به بیشترین سرعت اجرا، دسترسی مستقیم به APIهای ویندوز و رابط کاربری مدرن ۶۰/۱۲۰ فریم بر ثانیه.
- انتقال باینری‌های `ffmpeg.exe`، `ffprobe.exe` و `ffplay.exe` به پوشه `bin/` و راه‌اندازی مخزن Git با `.gitignore` بهینه.

---

## گام ۲: پیاده‌سازی هسته C++ و پل ارتباطی Thread-Safe
- پیاده‌سازی پنجره نیتیو Win32 با تم تیره ویندوز ۱۱ (`DWMWA_USE_IMMERSIVE_DARK_MODE`) و پشتیبانی از `WM_DROPFILES`.
- پیاده‌سازی `CutterBackend` برای اجرای مخفی FFmpeg (`CREATE_NO_WINDOW`) و خواندن پایپ خروجی به صورت غیرمسدودکننده.
- **حل چالش Thread-Safety در WebView2:** انتقال تمامی پیام‌های پس‌زمینه (`cut_progress`, `cut_complete`, `metadata_loaded`) از تردهای کارگر به ترد اصلی UI از طریق صف قفل‌دار (`std::mutex`) و پیام ویندوزی `WM_APP_DISPATCH_JSON` برای جلوگیری از خطای `RPC_E_WRONG_THREAD`.
- تکمیل پارسر JSON ([src/json_helper.h](file:///e:/projects/newProjectsAi/simpleVideoCutter/src/json_helper.h)) با تابع `unescape` برای پشتیبانی بی‌نقص از مسیرهای ویندوز.
- پشتیبانی از فایل‌های بدون پسوند از طریق ایجاد HardLink/کش موقت در `%TEMP%\SimpleVideoCutter_cache` (`PreparePlayablePath`).

---

## گام ۳: رفع چالش دقت برش (Frame-Accurate Cut) و سازگاری فرمت‌ها
- **چالش فریم‌های کلیدی (Sparse Keyframes):** در تست عملی روی ویدیوهایی که تعداد فریم کلیدی کمی دارند، روش `-c copy` مجبور به پرش به فریم کلیدی قبلی (ابتدای ویدیو) می‌شد. این محدودیت با پیاده‌سازی برش دقیق فریم به فریم (`-i input -ss start -t duration -c:v libx264 -preset ultrafast`) برطرف شد تا برش دقیقاً از میلی‌ثانیه انتخاب‌شده آغاز شود.
- **چالش کانتینر WebM و کدک‌های غیر MP4:** در تست برش فایل `.webm` خطای ناسازگاری کدک `libx264` با کانتینر WebM شناسایی و برطرف شد؛ خروجی پیش‌فرض حالت ویدیو روی `.mp4` تنظیم شد، صدای فرمت‌های غیر MP4 به `AAC` تبدیل گردید و در صورت انتخاب دستی پسوند `.webm` از `libvpx + libopus` استفاده می‌شود.

---

## گام ۴: ارتقا به رابط کاربری Pro Studio و پنل NLE
- حذف کامل اموجی‌ها و جایگزینی با آیکون‌های برداری SVG.
- اضافه شدن خط‌کش زمان، بزرگ‌نمایی تایم‌لاین (`1x`–`5x`)، لغزش کل بازه انتخابی با درگ بین دو هندلر، دکمه‌های تنظیم تک‌فریمی، انتخاب سرعت پخش، استخراج فریم PNG، خروجی MP3/GIF/Mute و متادیتای واقعی با `ffprobe`.
- بازطراحی بخش برش چندبخشی به صورت **NLE Segments Bin** با قابلیت تغییر نام بخش‌ها، بلوک‌های رنگی تعاملی روی تایم‌لاین و قابلیت **ادغام بخش‌ها (`StartMergeCut`)**.

---

## گام ۵: آیکون اختصاصی، یکپارچه‌سازی ویندوز و نصاب Inno Setup 7
- طراحی و تولید آیکون چندسایزه `assets/app_icon.ico` و کامپایل آن داخل فایل اجرایی از طریق [src/resource.rc](file:///e:/projects/newProjectsAi/simpleVideoCutter/src/resource.rc).
- ارتقای [src/RegistryHelper.h](file:///e:/projects/newProjectsAi/simpleVideoCutter/src/RegistryHelper.h) برای ثبت کامل در `RegisteredApplications`، `Capabilities\FileAssociations`، `OpenWithProgids`، `OpenWithList` و فراخوانی `SHChangeNotify`.
- ایجاد اسکریپت [installer.iss](file:///e:/projects/newProjectsAi/simpleVideoCutter/installer.iss) و ساخت فایل نصاب یک‌کلیکه [dist/SimpleVideoCutter_Setup.exe](file:///e:/projects/newProjectsAi/simpleVideoCutter/dist/SimpleVideoCutter_Setup.exe) و ثبت مجوز **GNU GPL v3.0** در [LICENSE](file:///e:/projects/newProjectsAi/simpleVideoCutter/LICENSE).
