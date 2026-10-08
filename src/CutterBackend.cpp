#include "CutterBackend.h"
#include <shobjidl.h>
#include <shellapi.h>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <regex>

namespace fs = std::filesystem;

static std::wstring GetExecutableDir() {
    wchar_t buffer[MAX_PATH];
    GetModuleFileNameW(NULL, buffer, MAX_PATH);
    fs::path p(buffer);
    return p.parent_path().wstring();
}

static std::string WStringToString(const std::wstring& wstr) {
    if (wstr.empty()) return std::string();
    int size = WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), NULL, 0, NULL, NULL);
    std::string str(size, 0);
    WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), &str[0], size, NULL, NULL);
    return str;
}

static std::wstring StringToWString(const std::string& str) {
    if (str.empty()) return std::wstring();
    int size = MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), NULL, 0);
    std::wstring wstr(size, 0);
    MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), &wstr[0], size);
    return wstr;
}

CutterBackend::CutterBackend() {
    m_appDir = GetExecutableDir();

    // Check bin/ffmpeg.exe relative to app or current directory
    std::vector<fs::path> searchPaths = {
        fs::path(m_appDir) / "bin" / "ffmpeg.exe",
        fs::path(m_appDir) / "ffmpeg.exe",
        fs::current_path() / "bin" / "ffmpeg.exe",
        fs::path(L"E:\\projects\\newProjectsAi\\noFormatVideo\\bin\\ffmpeg.exe")
    };

    for (const auto& p : searchPaths) {
        if (fs::exists(p)) {
            m_ffmpegPath = p.wstring();
            fs::path probe = p.parent_path() / "ffprobe.exe";
            if (fs::exists(probe)) {
                m_ffprobePath = probe.wstring();
            }
            break;
        }
    }
}

CutterBackend::~CutterBackend() {
    CancelCurrentCut();
}

std::wstring CutterBackend::GetFFmpegPath() const {
    return m_ffmpegPath;
}

std::wstring CutterBackend::GetFFprobePath() const {
    return m_ffprobePath;
}

std::wstring CutterBackend::PreparePlayablePath(const std::wstring& originalPath) {
    try {
        fs::path p(originalPath);
        std::wstring ext = p.extension().wstring();
        if (ext == L".mp4" || ext == L".webm" || ext == L".m4v") {
            return originalPath;
        }

        // For files without extension or raw video containers, create a cache link/file in %TEMP%
        wchar_t tempPath[MAX_PATH];
        GetTempPathW(MAX_PATH, tempPath);
        fs::path cacheDir = fs::path(tempPath) / "SimpleVideoCutter_cache";
        if (!fs::exists(cacheDir)) {
            fs::create_directories(cacheDir);
        }

        fs::path target = cacheDir / (p.filename().wstring() + L".mp4");
        if (fs::exists(target)) {
            return target.wstring();
        }

        // Try hard link first (instant, 0 disk space)
        if (CreateHardLinkW(target.wstring().c_str(), originalPath.c_str(), NULL)) {
            return target.wstring();
        }

        // If across different volumes, copy file or create symlink
        std::error_code ec;
        fs::copy_file(originalPath, target, fs::copy_options::overwrite_existing, ec);
        if (!ec) {
            return target.wstring();
        }
    } catch (...) {}

    return originalPath;
}

std::wstring CutterBackend::GenerateDefaultOutputPath(const std::wstring& inputPath, const std::wstring& suffix) {
    try {
        fs::path in(inputPath);
        fs::path parent = in.parent_path();
        std::wstring stem = in.stem().wstring();
        std::wstring ext = in.extension().wstring();
        std::wstring newStem = stem + (suffix.empty() ? L"_cut" : suffix);
        fs::path out = parent / (newStem + ext);
        
        // If file already exists, add numbered suffix to prevent overwriting
        int counter = 1;
        while (fs::exists(out)) {
            out = parent / (newStem + L"_" + std::to_wstring(counter) + ext);
            counter++;
        }
        return out.wstring();
    } catch (...) {
        return inputPath + L"_cut.mp4";
    }
}

std::wstring CutterBackend::SelectVideoFileDialog(HWND parentHwnd) {
    IFileOpenDialog* pFileOpen = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_FileOpenDialog, NULL, CLSCTX_ALL, IID_IFileOpenDialog, reinterpret_cast<void**>(&pFileOpen));
    if (SUCCEEDED(hr)) {
        COMDLG_FILTERSPEC rgSpec[] = {
            { L"All Video Files (*.mp4;*.mkv;*.mov;*.avi;*.webm;*.ts;*.m4v;*.flv;*)", L"*.mp4;*.mkv;*.mov;*.avi;*.webm;*.ts;*.m4v;*.flv;*.*" },
            { L"MP4 Video (*.mp4)", L"*.mp4" },
            { L"All Files (*.*)", L"*.*" }
        };
        pFileOpen->SetFileTypes(ARRAYSIZE(rgSpec), rgSpec);
        pFileOpen->SetTitle(L"Select Video File to Cut");

        hr = pFileOpen->Show(parentHwnd);
        if (SUCCEEDED(hr)) {
            IShellItem* pItem = nullptr;
            hr = pFileOpen->GetResult(&pItem);
            if (SUCCEEDED(hr)) {
                PWSTR pszFilePath = nullptr;
                hr = pItem->GetDisplayName(SIGDN_FILESYSPATH, &pszFilePath);
                if (SUCCEEDED(hr)) {
                    std::wstring result(pszFilePath);
                    CoTaskMemFree(pszFilePath);
                    pItem->Release();
                    pFileOpen->Release();
                    return result;
                }
                pItem->Release();
            }
        }
        pFileOpen->Release();
    }
    return L"";
}

std::wstring CutterBackend::SelectSaveFileDialog(HWND parentHwnd, const std::wstring& defaultFilename) {
    IFileSaveDialog* pFileSave = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_FileSaveDialog, NULL, CLSCTX_ALL, IID_IFileSaveDialog, reinterpret_cast<void**>(&pFileSave));
    if (SUCCEEDED(hr)) {
        if (!defaultFilename.empty()) {
            fs::path p(defaultFilename);
            pFileSave->SetFileName(p.filename().wstring().c_str());
        }
        pFileSave->SetTitle(L"Save Cut Video As");
        hr = pFileSave->Show(parentHwnd);
        if (SUCCEEDED(hr)) {
            IShellItem* pItem = nullptr;
            hr = pFileSave->GetResult(&pItem);
            if (SUCCEEDED(hr)) {
                PWSTR pszFilePath = nullptr;
                hr = pItem->GetDisplayName(SIGDN_FILESYSPATH, &pszFilePath);
                if (SUCCEEDED(hr)) {
                    std::wstring result(pszFilePath);
                    CoTaskMemFree(pszFilePath);
                    pItem->Release();
                    pFileSave->Release();
                    return result;
                }
                pItem->Release();
            }
        }
        pFileSave->Release();
    }
    return L"";
}

bool CutterBackend::StartLosslessCut(
    const CutRequest& request,
    std::function<void(double percent, const std::string& status)> onProgress,
    std::function<void(bool success, const std::wstring& outputPath, const std::string& errorMsg)> onComplete
) {
    if (m_isCutting) {
        if (onComplete) onComplete(false, L"", "Another cut operation is already running.");
        return false;
    }

    if (m_ffmpegPath.empty() || !fs::exists(m_ffmpegPath)) {
        if (onComplete) onComplete(false, L"", "ffmpeg.exe not found in bin directory.");
        return false;
    }

    if (!fs::exists(request.inputPath)) {
        if (onComplete) onComplete(false, L"", "Input video file does not exist.");
        return false;
    }

    std::wstring finalOutput = request.customOutputPath;
    if (finalOutput.empty()) {
        finalOutput = GenerateDefaultOutputPath(request.inputPath, request.suffix);
    }

    double startSec = request.startTime;
    double endSec = request.endTime;
    if (endSec <= startSec) {
        if (onComplete) onComplete(false, L"", "End time must be greater than start time.");
        return false;
    }
    double duration = endSec - startSec;

    m_isCutting = true;
    m_cancelRequested = false;

    // Run cutting in dedicated background worker thread
    std::thread([this, request, finalOutput, startSec, duration, onProgress, onComplete]() {
        std::wostringstream cmd;
        if (request.exactCut) {
            // Frame-Accurate Cut: cuts at the EXACT specified millisecond
            // -i <input> -ss <start> -t <duration> -c:v libx264 -crf 18 -preset ultrafast -c:a copy -avoid_negative_ts make_zero -y <output>
            cmd << L"\"" << m_ffmpegPath << L"\" -hide_banner -v error -stats -i \""
                << request.inputPath << L"\" -ss "
                << std::fixed << std::setprecision(3) << startSec
                << L" -t "
                << std::fixed << std::setprecision(3) << duration
                << L" -c:v libx264 -crf 18 -preset ultrafast -c:a copy -avoid_negative_ts make_zero -y \""
                << finalOutput << L"\"";
        } else {
            // Fast Keyframe Stream Copy:
            // -ss <start> -i <input> -t <duration> -c copy -avoid_negative_ts make_zero -y <output>
            cmd << L"\"" << m_ffmpegPath << L"\" -hide_banner -v error -stats -ss "
                << std::fixed << std::setprecision(3) << startSec
                << L" -i \"" << request.inputPath << L"\" -t "
                << std::fixed << std::setprecision(3) << duration
                << L" -c copy -avoid_negative_ts make_zero -y \"" << finalOutput << L"\"";
        }

        std::wstring cmdLine = cmd.str();

        HANDLE hChildStd_OUT_Rd = NULL;
        HANDLE hChildStd_OUT_Wr = NULL;

        SECURITY_ATTRIBUTES saAttr;
        saAttr.nLength = sizeof(SECURITY_ATTRIBUTES);
        saAttr.bInheritHandle = TRUE;
        saAttr.lpSecurityDescriptor = NULL;

        CreatePipe(&hChildStd_OUT_Rd, &hChildStd_OUT_Wr, &saAttr, 0);
        SetHandleInformation(hChildStd_OUT_Rd, HANDLE_FLAG_INHERIT, 0);

        STARTUPINFOW si;
        ZeroMemory(&si, sizeof(si));
        si.cb = sizeof(si);
        si.hStdError = hChildStd_OUT_Wr;
        si.hStdOutput = hChildStd_OUT_Wr;
        si.dwFlags |= STARTF_USESTDHANDLES;

        PROCESS_INFORMATION pi;
        ZeroMemory(&pi, sizeof(pi));

        std::vector<wchar_t> cmdBuffer(cmdLine.begin(), cmdLine.end());
        cmdBuffer.push_back(0);

        BOOL success = CreateProcessW(
            NULL,
            cmdBuffer.data(),
            NULL,
            NULL,
            TRUE,
            CREATE_NO_WINDOW,
            NULL,
            NULL,
            &si,
            &pi
        );

        CloseHandle(hChildStd_OUT_Wr);

        if (!success) {
            CloseHandle(hChildStd_OUT_Rd);
            m_isCutting = false;
            if (onComplete) onComplete(false, L"", "Failed to start FFmpeg process.");
            return;
        }

        m_currentProcess = pi.hProcess;

        // Read pipe output
        char buffer[1024];
        DWORD bytesRead = 0;
        std::string accumulated;
        std::regex timeRegex(R"(time=(\d+):(\d+):(\d+\.?\d*))");

        while (ReadFile(hChildStd_OUT_Rd, buffer, sizeof(buffer) - 1, &bytesRead, NULL) && bytesRead > 0) {
            if (m_cancelRequested) {
                TerminateProcess(pi.hProcess, 1);
                break;
            }
            buffer[bytesRead] = '\0';
            accumulated += buffer;

            // Look for time=HH:MM:SS.ms in FFmpeg stats
            std::smatch match;
            std::string temp = accumulated;
            while (std::regex_search(temp, match, timeRegex)) {
                try {
                    int h = std::stoi(match[1].str());
                    int m = std::stoi(match[2].str());
                    double s = std::stod(match[3].str());
                    double currentProgressSec = h * 3600 + m * 60 + s;
                    double pct = (duration > 0.0) ? (currentProgressSec / duration) * 100.0 : 0.0;
                    if (pct > 100.0) pct = 100.0;
                    if (onProgress) onProgress(pct, "Cutting video stream...");
                } catch (...) {}
                temp = match.suffix().str();
            }
            if (accumulated.size() > 4096) accumulated = accumulated.substr(accumulated.size() - 1024);
        }

        WaitForSingleObject(pi.hProcess, INFINITE);

        DWORD exitCode = 0;
        GetExitCodeProcess(pi.hProcess, &exitCode);

        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
        CloseHandle(hChildStd_OUT_Rd);

        m_currentProcess = nullptr;
        m_isCutting = false;

        if (m_cancelRequested) {
            if (fs::exists(finalOutput)) {
                try { fs::remove(finalOutput); } catch (...) {}
            }
            if (onComplete) onComplete(false, L"", "Operation cancelled by user.");
            return;
        }

        if (exitCode == 0 && fs::exists(finalOutput)) {
            if (onProgress) onProgress(100.0, "Complete!");
            if (onComplete) onComplete(true, finalOutput, "");
        } else {
            std::string err = accumulated.empty() ? "FFmpeg exited with error code " + std::to_string(exitCode) : accumulated;
            if (onComplete) onComplete(false, L"", err);
        }
    }).detach();

    return true;
}

void CutterBackend::CancelCurrentCut() {
    m_cancelRequested = true;
    if (m_currentProcess != nullptr) {
        TerminateProcess(m_currentProcess, 1);
    }
}

bool CutterBackend::OpenFileInDefaultPlayer(const std::wstring& filePath) {
    if (!fs::exists(filePath)) return false;
    HINSTANCE res = ShellExecuteW(NULL, L"open", filePath.c_str(), NULL, NULL, SW_SHOWNORMAL);
    return (reinterpret_cast<INT_PTR>(res) > 32);
}

bool CutterBackend::RevealInExplorer(const std::wstring& filePath) {
    if (!fs::exists(filePath)) return false;
    std::wstring param = L"/select,\"" + filePath + L"\"";
    HINSTANCE res = ShellExecuteW(NULL, L"open", L"explorer.exe", param.c_str(), NULL, SW_SHOWNORMAL);
    return (reinterpret_cast<INT_PTR>(res) > 32);
}
