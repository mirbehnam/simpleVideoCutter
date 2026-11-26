# Simple Video Cutter — Pro Studio (C++20 / Win32)

> [English](#english) | [فارسی](#-نسخه-فارسی)

<a id="english"></a>

A modern, fast, frame-accurate desktop video cutter and trimmer built with **C++ (C++20 / Win32)** and **Microsoft Edge WebView2** for Windows 10 and Windows 11. Features a dark studio UI, filmstrip timeline with zoom, floating frame preview above trim handles, draggable selection range sliding, multi-segment NLE cut bin (batch export & merge), multi-language support, and a 1-click Inno Setup 7 installer.

![Simple Video Cutter Pro Studio](assets/screenshot.png)

---

## Key Features

- **Frame-Accurate Trimming:** Cuts cleanly at the exact millisecond selected (`libx264` with selectable CRF 16/18/22 quality and `ultrafast` preset) with direct audio copy (or AAC transcoding for WebM/AVI/WMV/FLV inputs).
- **Pro Studio Dark UI:** Clean, emoji-free dark interface with crisp monochrome SVG icons, native Windows 11 dark titlebar (`DWMWA_USE_IMMERSIVE_DARK_MODE`), and hardware-accelerated rendering.
- **Interactive Filmstrip Timeline:**
  - Automatically generates 16 storyboard thumbnails across the timeline.
  - Time ruler with `1.0x`–`5.0x` timeline zoom for millisecond-level precision.
  - Single-click anywhere on the timeline to seek while preserving play/pause state.
  - Drag the green selection region between `IN` and `OUT` handles to slide the entire range without changing its duration.
- **Floating Handle Preview Bubble:** Hovering or dragging the `IN`/`OUT` handles (or scrubbing the timeline) displays a live frame preview and exact timestamp directly above the handle.
- **NLE Multi-Segment Cut Bin:**
  - Add multiple named cut ranges (`M`), view color-coded segment blocks on the timeline, preview individual clips, export all separately (Batch Export), or **merge all segments into a single video**.
- **Multi-Format Export & Tools:**
  - Export as **Video (MP4)**, **Audio Only (MP3)**, or **Animated GIF**, with an optional **Mute Audio** toggle.
  - Capture lossless full-resolution **PNG Frame Snapshots** (`P`).
  - Real media metadata inspection (`ffprobe.exe`), playback speed (`0.25x`–`2.0x`), recent files history, Drag & Drop, and raw extensionless video support.
- **Multi-Language Support (6 Languages):** Persian (`fa`), English (`en`), Arabic (`ar`), Russian (`ru`), Urdu (`ur`), and Hindi (`hi`) with automatic RTL/LTR layout switching—selectable during installation or live inside the app.
- **Windows Explorer Integration:** Registers in Windows 11 **Open with** and Explorer context menu (`Open with Simple Video Cutter`).

---

## Installation & Usage

### Option 1: 1-Click Windows Installer (Recommended)
Run the Inno Setup 7 installer:
```text
dist\SimpleVideoCutter_Setup.exe
```
Choose your preferred language in the setup dialog (Persian, English, Arabic, Russian, Urdu, or Hindi). No administrator privileges required.

### Option 2: Portable Execution
Run [dist/SimpleVideoCutter.exe](file:///e:/projects/newProjectsAi/simpleVideoCutter/dist/SimpleVideoCutter.exe) or [run.bat](file:///e:/projects/newProjectsAi/simpleVideoCutter/run.bat).

### Option 3: Build from Source
1. Run [build.bat](file:///e:/projects/newProjectsAi/simpleVideoCutter/build.bat) to compile the C++20 binary, embed the icon resource, and stage `dist/`.
2. *(Optional)* Compile [installer.iss](file:///e:/projects/newProjectsAi/simpleVideoCutter/installer.iss) with **Inno Setup 7** to generate `dist\SimpleVideoCutter_Setup.exe`.

---

## Keyboard Shortcuts

| Key | Action |
| :--- | :--- |
| `Space` | Play / Pause video |
| `I` | Set Start point (`IN`) at current playhead |
| `O` | Set End point (`OUT`) at current playhead |
| `M` | Add current range to the Cut Segments Bin |
| `Left` / `Right` | Step backward / forward 1 frame (uses real video FPS) |
| `Shift + Left` / `Right` | Jump 1 second backward / forward |
| `Home` / `End` | Jump to Start / End handle |
| `P` | Capture current frame as `PNG` |
| `Ctrl + S` | Cut and save output |

---

## Project Structure

```text
simpleVideoCutter/
├── assets/
│   ├── app_icon.ico              # Multi-resolution application icon (16px–256px)
│   ├── app_icon.png              # PNG icon asset
│   └── isl/                      # Custom Inno Setup language files (Persian, Urdu, Hindi)
├── bin/                          # FFmpeg binaries (ffmpeg.exe, ffprobe.exe, ffplay.exe)
├── src/                          # C++20 / Win32 native source files
│   ├── main.cpp                  # Win32 window, WebView2 host, thread-safe IPC queue
│   ├── CutterBackend.h           # Backend interfaces and request structures
│   ├── CutterBackend.cpp         # FFmpeg/FFprobe execution, merge, PNG snapshot
│   ├── RegistryHelper.h          # Windows 11 Open With & context menu registration
│   ├── json_helper.h             # Lightweight JSON parser/serializer with unescape
│   └── resource.rc               # Windows icon resource definition
├── ui/                           # Frontend studio UI (HTML5 / CSS3 / ES6+)
│   ├── index.html                # Studio layout, shortcuts modal, NLE segments bin
│   ├── style.css                 # Dark theme, timeline, handles, and segment blocks
│   ├── i18n.js                   # 6-language translation dictionary (fa, en, ar, ru, ur, hi)
│   └── app.js                    # Timeline, zoom, range drag, filmstrip, IPC logic
├── vendor/webview2/              # Microsoft Edge WebView2 SDK headers & loader
├── build.bat                     # One-click MSVC x64 build script
├── installer.iss                 # Multi-language Inno Setup 7 installer script
├── FEATURES.md                   # Detailed feature documentation
├── STEPS.md                      # Step-by-step architecture & development notes
├── TECHNOLOGIES.md               # Technical stack & FFmpeg pipeline details
├── LICENSE                       # GNU General Public License v3.0
└── README.md                     # Bilingual project documentation
```

---

## System Requirements
- **OS:** Windows 10 or Windows 11 (64-bit)
- **Runtime:** Microsoft Edge WebView2 Runtime (pre-installed on Windows 11 and modern Windows 10)
- **Build:** Visual Studio 2022 or 2026 (C++ Desktop Development) & Inno Setup 7 (for packaging)

---

## License
Released under the **GNU General Public License v3.0 (GPL-3.0)**. See [LICENSE](file:///e:/projects/newProjectsAi/simpleVideoCutter/LICENSE) for full terms.

---
---

<a id="-نسخه-فارسی"></a>

# Simple Video Cutter — نسخه فارسی (C++20 / Win32)

یک نرم‌افزار دسکتاپ مدرن، سریع و حرفه‌ای به زبان **C++ (C++20 / Win32)** برای ویرایش و برش دقیق ویدیو، استخراج صدا و ساخت GIF روی ویندوز ۱۰ و ۱۱، مجهز به رابط کاربری استودیویی تیره، نوار تایم‌لاین بندانگشتی، پیش‌نمایش شناور بالای هندلرها، پنل برش چندبخشی (NLE Cut Bin)، پشتیبانی از ۶ زبان و نصاب اختصاصی یک‌کلیکه (Inno Setup 7).

---

## ویژگی‌های کلیدی

- **برش دقیق فریم به فریم (Frame-Accurate Cut):** برش دقیق از میلی‌ثانیه انتخاب‌شده (بدون بازگشت ناخواسته به فریم کلیدی قبلی) با حفظ کیفیت تصویر (`libx264` با کیفیت قابل انتخاب CRF 16/18/22) و کپی مستقیم صدا.
- **رابط کاربری استودیویی (Pro Studio Dark UI):** طراحی حرفه‌ای، بدون اموجی، همراه با آیکون‌های برداری SVG، تم تیره نیتیو ویندوز ۱۱ (`DWMWA_USE_IMMERSIVE_DARK_MODE`) و رندرینگ شتاب‌یافته سخت‌افزاری.
- **تایم‌لاین پیشرفته با نوار بندانگشتی (Filmstrip) و خط‌کش زمان:**
  - نمایش ۱۶ تصویر بندانگشتی صحنه‌های ویدیو در طول نوار زمان.
  - بزرگ‌نمایی تایم‌لاین (`1.0x` تا `5.0x`) برای تنظیم دقیق نقاط برش در ویدیوهای طولانی.
  - ناوبری با تک‌کلیک روی هر نقطه از نوار زمان با حفظ وضعیت پخش یا توقف.
  - جابجایی کل بازه انتخاب‌شده با کشیدن (Drag) ناحیه سبز رنگ بین هندلر `IN` و `OUT`.
- **پیش‌نمایش شناور زنده بالای هندلرها:** هنگام حرکت دادن هندلر شروع، پایان یا جابجایی بازه، کادر پیش‌نمایش فریم دقیق و زمان میلی‌ثانیه‌ای مستقیماً بالای هندلر نمایش داده می‌شود.
- **پنل حرفه‌ای بخش‌های برش (NLE Segments Bin):**
  - افزودن چندین بازه زمانی با نام دلخواه، نمایش بلوک‌های رنگی روی تایم‌لاین، پیش‌نمایش تکی هر بخش، خروجی جداگانه (Batch Export) و **ادغام تمام بخش‌ها در یک فایل ویدیوی واحد (Merge)**.
- **خروجی چندفرمته و ابزارهای جانبی:**
  - خروجی **ویدیو (MP4)**، **فقط صدا (MP3)**، **تصویر متحرک (GIF)** و گزینه **حذف صدا (Mute)**.
  - ذخیره تک‌فریم با کیفیت اصلی به صورت **PNG** (`P`).
  - پشتیبانی از **Drag & Drop**، فایل‌های **WebM / MKV / AVI / MOV** و فایل‌های **بدون پسوند** (`noFormatVideo`).
- **پشتیبانی از ۶ زبان زنده:** فارسی (`fa`)، انگلیسی (`en`)، عربی (`ar`)، روسی (`ru`)، اردو (`ur`) و هندی (`hi`) با تغییر خودکار چیدمان `RTL`/`LTR`، قابل انتخاب هم هنگام نصب و هم داخل برنامه.
- **یکپارچه‌سازی با ویندوز (Open With & Context Menu):** ثبت در منوی **Open with** و منوی راست‌کلیک ویندوز اکسپلورر برای باز کردن مستقیم فایل‌های ویدیویی.

---

## نصب و اجرا

### روش ۱: نصب یک‌کلیکه با نصاب ویندوز (پیشنهادی)
فایل نصاب آماده را اجرا کنید:
```text
dist\SimpleVideoCutter_Setup.exe
```
در همان پنجره ابتدایی، زبان مورد نظر خود (فارسی، English، العربية، Русский، اردو یا हिन्दी) را انتخاب کنید. نصب بدون نیاز به دسترسی Administrator انجام می‌شود.

### روش ۲: اجرای مستقیم نسخه پرتابل
فایل اجرایی [dist/SimpleVideoCutter.exe](file:///e:/projects/newProjectsAi/simpleVideoCutter/dist/SimpleVideoCutter.exe) یا اسکریپت [run.bat](file:///e:/projects/newProjectsAi/simpleVideoCutter/run.bat) را اجرا کنید.

### روش ۳: کامپایل از سورس‌کد
1. اجرای [build.bat](file:///e:/projects/newProjectsAi/simpleVideoCutter/build.bat) برای کامپایل هسته C++، ریسورس آیکون و کپی فایل‌ها به `dist/`.
2. *(اختیاری)* کامپایل اسکریپت [installer.iss](file:///e:/projects/newProjectsAi/simpleVideoCutter/installer.iss) با **Inno Setup 7** جهت تولید `dist\SimpleVideoCutter_Setup.exe`.

---

## کلیدهای میانبر (Keyboard Shortcuts)

| کلید | عملکرد |
| :--- | :--- |
| `Space` | پخش / توقف ویدیو |
| `I` | ثبت موقعیت فعلی به عنوان نقطه شروع (`IN`) |
| `O` | ثبت موقعیت فعلی به عنوان نقطه پایان (`OUT`) |
| `M` | افزودن بازه فعلی به پنل بخش‌های برش |
| `Left` / `Right` | حرکت فریم به فریم (بر اساس FPS واقعی ویدیو) |
| `Shift + Left` / `Right` | پرش ۱ ثانیه‌ای به عقب / جلو |
| `Home` / `End` | پرش به نقطه شروع / پایان محدوده برش |
| `P` | ذخیره تصویر از فریم فعلی به صورت `PNG` |
| `Ctrl + S` | اجرای برش و ذخیره فایل خروجی |

---

## مجوز انتشار (License)
این پروژه تحت مجوز **GNU General Public License v3.0 (GPL-3.0)** منتشر شده است. متن کامل مجوز در فایل [LICENSE](file:///e:/projects/newProjectsAi/simpleVideoCutter/LICENSE) موجود است.
