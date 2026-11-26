#include "CutterBackend.h"
#include "json_helper.h"
#include <shobjidl.h>
#include <shellapi.h>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <regex>

namespace fs = std::filesystem;

static std::wstring GetExecutableDir() {
    wchar_t buffer[MAX_PATH];
    GetModuleFileNameW(NULL, buffer, MAX_PATH);
    fs::path p(buffer);
    return p.parent_path().wstring();
}

static std::string RunHiddenCommandOutput(const std::wstring& cmdLine) {
    HANDLE hRd = NULL, hWr = NULL;
    SECURITY_ATTRIBUTES sa{ sizeof(SECURITY_ATTRIBUTES), NULL, TRUE };
    if (!CreatePipe(&hRd, &hWr, &sa, 0)) return "";
    SetHandleInformation(hRd, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.hStdOutput = hWr;
    si.hStdError = hWr;
    si.dwFlags = STARTF_USESTDHANDLES;

    PROCESS_INFORMATION pi{};
    std::vector<wchar_t> buf(cmdLine.begin(), cmdLine.end());
    buf.push_back(0);

    BOOL ok = CreateProcessW(NULL, buf.data(), NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi);
    CloseHandle(hWr);

    std::string output;
    if (ok) {
        char chunk[2048];
        DWORD bytesRead = 0;
        while (ReadFile(hRd, chunk, sizeof(chunk) - 1, &bytesRead, NULL) && bytesRead > 0) {
            chunk[bytesRead] = '\0';
            output += chunk;
        }
        WaitForSingleObject(pi.hProcess, 5000);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
    }
    CloseHandle(hRd);
    return output;
}

CutterBackend::CutterBackend() {
    m_appDir = GetExecutableDir();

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
        for (auto& c : ext) c = towlower(c);
        if (ext == L".mp4" || ext == L".webm" || ext == L".m4v") {
            return originalPath;
        }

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

        if (CreateHardLinkW(target.wstring().c_str(), originalPath.c_str(), NULL)) {
            return target.wstring();
        }

        std::error_code ec;
        fs::copy_file(originalPath, target, fs::copy_options::overwrite_existing, ec);
        if (!ec) {
            return target.wstring();
        }
    } catch (...) {}

    return originalPath;
}

std::wstring CutterBackend::GenerateDefaultOutputPath(
    const std::wstring& inputPath,
    const std::wstring& suffix,
    const std::wstring& overrideExt
) {
    try {
        fs::path in(inputPath);
        fs::path parent = in.parent_path();
        std::wstring stem = in.stem().wstring();
        std::wstring ext = overrideExt.empty() ? in.extension().wstring() : overrideExt;
        if (ext.empty()) ext = L".mp4";

        std::wstring sfx = suffix.empty() ? L"_cut" : suffix;
        if (sfx.front() != L'_' && sfx.front() != L'-') {
            sfx = L"_" + sfx;
        }

        std::wstring newStem = stem + sfx;
        fs::path out = parent / (newStem + ext);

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

void CutterBackend::GetVideoMetadataAsync(
    const std::wstring& inputPath,
    std::function<void(const VideoMetadata& meta)> onComplete
) {
    std::thread([this, inputPath, onComplete]() {
        VideoMetadata meta;
        try {
            if (!fs::exists(inputPath)) {
                if (onComplete) onComplete(meta);
                return;
            }
            meta.fileSizeBytes = fs::file_size(inputPath);
            meta.success = true;

            if (!m_ffprobePath.empty() && fs::exists(m_ffprobePath)) {
                std::wostringstream cmd;
                cmd << L"\"" << m_ffprobePath
                    << L"\" -v quiet -print_format json -show_format -show_streams \""
                    << inputPath << L"\"";
                std::string jsonOut = RunHiddenCommandOutput(cmd.str());

                if (!jsonOut.empty()) {
                    // Extract video stream info
                    size_t vPos = jsonOut.find("\"codec_type\": \"video\"");
                    if (vPos == std::string::npos) vPos = jsonOut.find("\"codec_type\":\"video\"");
                    if (vPos != std::string::npos) {
                        size_t blockStart = jsonOut.rfind('{', vPos);
                        size_t blockEnd = jsonOut.find('}', vPos);
                        if (blockStart != std::string::npos && blockEnd != std::string::npos) {
                            std::string vBlock = jsonOut.substr(blockStart, blockEnd - blockStart + 1);
                            meta.videoCodec = JsonHelper::getString(vBlock, "codec_name");
                            meta.width = JsonHelper::getInt(vBlock, "width", 0);
                            meta.height = JsonHelper::getInt(vBlock, "height", 0);
                            std::string rFps = JsonHelper::getString(vBlock, "r_frame_rate");
                            if (!rFps.empty()) {
                                size_t slash = rFps.find('/');
                                if (slash != std::string::npos) {
                                    try {
                                        double num = std::stod(rFps.substr(0, slash));
                                        double den = std::stod(rFps.substr(slash + 1));
                                        if (den > 0) {
                                            std::ostringstream fpsSs;
                                            fpsSs << std::fixed << std::setprecision(2) << (num / den);
                                            meta.fps = fpsSs.str();
                                        }
                                    } catch (...) {}
                                }
                            }
                        }
                    }

                    // Extract audio stream info
                    size_t aPos = jsonOut.find("\"codec_type\": \"audio\"");
                    if (aPos == std::string::npos) aPos = jsonOut.find("\"codec_type\":\"audio\"");
                    if (aPos != std::string::npos) {
                        size_t blockStart = jsonOut.rfind('{', aPos);
                        size_t blockEnd = jsonOut.find('}', aPos);
                        if (blockStart != std::string::npos && blockEnd != std::string::npos) {
                            std::string aBlock = jsonOut.substr(blockStart, blockEnd - blockStart + 1);
                            meta.audioCodec = JsonHelper::getString(aBlock, "codec_name");
                        }
                    }

                    // Extract format duration & bitrate
                    size_t fmtPos = jsonOut.find("\"format\"");
                    if (fmtPos != std::string::npos) {
                        std::string fmtSub = jsonOut.substr(fmtPos);
                        std::string durStr = JsonHelper::getString(fmtSub, "duration");
                        if (!durStr.empty()) {
                            try { meta.duration = std::stod(durStr); } catch (...) {}
                        }
                        std::string brStr = JsonHelper::getString(fmtSub, "bit_rate");
                        if (!brStr.empty()) {
                            try { meta.bitrate = std::stoll(brStr); } catch (...) {}
                        }
                    }
                }
            }
        } catch (...) {}

        if (onComplete) onComplete(meta);
    }).detach();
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

bool CutterBackend::StartCut(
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

    std::wstring overrideExt = L".mp4";
    if (request.audioOnly) overrideExt = L".mp3";
    else if (request.exportGif) overrideExt = L".gif";

    std::wstring finalOutput = request.customOutputPath;
    if (finalOutput.empty()) {
        finalOutput = GenerateDefaultOutputPath(request.inputPath, request.suffix, overrideExt);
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

    std::thread([this, request, finalOutput, startSec, duration, onProgress, onComplete]() {
        std::wostringstream cmd;
        cmd << L"\"" << m_ffmpegPath << L"\" -hide_banner -v error -stats -i \""
            << request.inputPath << L"\" -ss "
            << std::fixed << std::setprecision(3) << startSec
            << L" -t "
            << std::fixed << std::setprecision(3) << duration;

        if (request.audioOnly) {
            cmd << L" -vn -c:a libmp3lame -q:a 2";
        } else if (request.exportGif) {
            cmd << L" -vf \"fps=15,scale=640:-1:flags=lanczos,split[s0][s1];[s0]palettegen[p];[s1][p]paletteuse\" -loop 0";
        } else {
            fs::path outP(finalOutput);
            std::wstring outExt = outP.extension().wstring();
            for (auto& c : outExt) c = towlower(c);

            fs::path inP(request.inputPath);
            std::wstring inExt = inP.extension().wstring();
            for (auto& c : inExt) c = towlower(c);

            int crfVal = (request.crf >= 10 && request.crf <= 30) ? request.crf : 18;
            if (outExt == L".webm") {
                cmd << L" -c:v libvpx -crf " << crfVal << L" -b:v 0 -deadline realtime";
                if (request.muteAudio) cmd << L" -an";
                else cmd << L" -c:a libopus";
            } else {
                cmd << L" -c:v libx264 -crf " << crfVal << L" -preset ultrafast";
                if (request.muteAudio) {
                    cmd << L" -an";
                } else if (inExt == L".webm" || inExt == L".ogv" || inExt == L".avi" || inExt == L".wmv" || inExt == L".flv") {
                    cmd << L" -c:a aac -b:a 192k";
                } else {
                    cmd << L" -c:a copy";
                }
            }
            cmd << L" -avoid_negative_ts make_zero";
        }

        cmd << L" -y \"" << finalOutput << L"\"";
        std::wstring cmdLine = cmd.str();

        HANDLE hChildStd_OUT_Rd = NULL;
        HANDLE hChildStd_OUT_Wr = NULL;

        SECURITY_ATTRIBUTES saAttr{ sizeof(SECURITY_ATTRIBUTES), NULL, TRUE };
        CreatePipe(&hChildStd_OUT_Rd, &hChildStd_OUT_Wr, &saAttr, 0);
        SetHandleInformation(hChildStd_OUT_Rd, HANDLE_FLAG_INHERIT, 0);

        STARTUPINFOW si{};
        si.cb = sizeof(si);
        si.hStdError = hChildStd_OUT_Wr;
        si.hStdOutput = hChildStd_OUT_Wr;
        si.dwFlags |= STARTF_USESTDHANDLES;

        PROCESS_INFORMATION pi{};
        std::vector<wchar_t> cmdBuffer(cmdLine.begin(), cmdLine.end());
        cmdBuffer.push_back(0);

        BOOL success = CreateProcessW(
            NULL, cmdBuffer.data(), NULL, NULL, TRUE,
            CREATE_NO_WINDOW, NULL, NULL, &si, &pi
        );

        CloseHandle(hChildStd_OUT_Wr);

        if (!success) {
            CloseHandle(hChildStd_OUT_Rd);
            m_isCutting = false;
            if (onComplete) onComplete(false, L"", "Failed to start FFmpeg process.");
            return;
        }

        m_currentProcess = pi.hProcess;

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
                    if (onProgress) onProgress(pct, "Processing media stream...");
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

bool CutterBackend::StartMergeCut(
    const MergeRequest& request,
    std::function<void(double percent, const std::string& status)> onProgress,
    std::function<void(bool success, const std::wstring& outputPath, const std::string& errorMsg)> onComplete
) {
    if (m_isCutting) {
        if (onComplete) onComplete(false, L"", "Another operation is already running.");
        return false;
    }
    if (m_ffmpegPath.empty() || !fs::exists(m_ffmpegPath) || !fs::exists(request.inputPath)) {
        if (onComplete) onComplete(false, L"", "FFmpeg or input video not found.");
        return false;
    }
    if (request.segments.empty()) {
        if (onComplete) onComplete(false, L"", "No segments provided to merge.");
        return false;
    }

    std::wstring finalOutput = request.customOutputPath;
    if (finalOutput.empty()) {
        finalOutput = GenerateDefaultOutputPath(request.inputPath, request.suffix, L".mp4");
    }

    m_isCutting = true;
    m_cancelRequested = false;

    std::thread([this, request, finalOutput, onProgress, onComplete]() {
        wchar_t tempPath[MAX_PATH];
        GetTempPathW(MAX_PATH, tempPath);
        fs::path tempDir = fs::path(tempPath) / L"SimpleVideoCutter_merge";
        std::error_code ec;
        fs::create_directories(tempDir, ec);

        fs::path inP(request.inputPath);
        std::wstring inExt = inP.extension().wstring();
        for (auto& c : inExt) c = towlower(c);
        bool reencodeAudio = (inExt == L".webm" || inExt == L".ogv" || inExt == L".avi" || inExt == L".wmv" || inExt == L".flv");

        std::vector<fs::path> tempParts;
        int total = static_cast<int>(request.segments.size());
        int crfVal = (request.crf >= 10 && request.crf <= 30) ? request.crf : 18;

        for (int i = 0; i < total; ++i) {
            if (m_cancelRequested) break;
            const auto& seg = request.segments[i];
            double dur = seg.endTime - seg.startTime;
            if (dur <= 0.0) continue;

            if (onProgress) {
                double pct = (static_cast<double>(i) / (total + 1)) * 100.0;
                onProgress(pct, "Encoding segment " + std::to_string(i + 1) + " of " + std::to_string(total) + "...");
            }

            fs::path partPath = tempDir / (L"part_" + std::to_wstring(i) + L".mp4");
            std::wostringstream cmd;
            cmd << L"\"" << m_ffmpegPath << L"\" -hide_banner -v error -i \""
                << request.inputPath << L"\" -ss "
                << std::fixed << std::setprecision(3) << seg.startTime
                << L" -t "
                << std::fixed << std::setprecision(3) << dur
                << L" -c:v libx264 -crf " << crfVal << L" -preset ultrafast";
            if (request.muteAudio) cmd << L" -an";
            else if (reencodeAudio) cmd << L" -c:a aac -b:a 192k";
            else cmd << L" -c:a copy";
            cmd << L" -avoid_negative_ts make_zero -y \"" << partPath.wstring() << L"\"";

            RunHiddenCommandOutput(cmd.str());
            if (fs::exists(partPath)) {
                tempParts.push_back(partPath);
            }
        }

        if (m_cancelRequested || tempParts.empty()) {
            for (const auto& p : tempParts) fs::remove(p, ec);
            m_isCutting = false;
            if (onComplete) onComplete(false, L"", m_cancelRequested ? "Cancelled by user." : "Failed to prepare segments.");
            return;
        }

        if (onProgress) {
            onProgress(90.0, "Merging segments...");
        }

        fs::path listFile = tempDir / L"concat_list.txt";
        {
            HANDLE hFile = CreateFileW(listFile.wstring().c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
            if (hFile != INVALID_HANDLE_VALUE) {
                for (const auto& p : tempParts) {
                    std::wstring line = L"file '" + p.wstring() + L"'\r\n";
                    int sz = WideCharToMultiByte(CP_UTF8, 0, line.c_str(), (int)line.size(), NULL, 0, NULL, NULL);
                    std::string u8(sz, 0);
                    WideCharToMultiByte(CP_UTF8, 0, line.c_str(), (int)line.size(), &u8[0], sz, NULL, NULL);
                    DWORD written = 0;
                    WriteFile(hFile, u8.data(), (DWORD)u8.size(), &written, NULL);
                }
                CloseHandle(hFile);
            }
        }

        std::wostringstream mergeCmd;
        mergeCmd << L"\"" << m_ffmpegPath << L"\" -hide_banner -v error -f concat -safe 0 -i \""
                 << listFile.wstring() << L"\" -c copy -y \"" << finalOutput << L"\"";
        std::string err = RunHiddenCommandOutput(mergeCmd.str());

        for (const auto& p : tempParts) fs::remove(p, ec);
        fs::remove(listFile, ec);
        m_isCutting = false;

        if (fs::exists(finalOutput)) {
            if (onProgress) onProgress(100.0, "Complete!");
            if (onComplete) onComplete(true, finalOutput, "");
        } else {
            if (onComplete) onComplete(false, L"", err.empty() ? "Failed to merge segments." : err);
        }
    }).detach();

    return true;
}

void CutterBackend::CaptureFrameAsync(
    const std::wstring& inputPath,
    double timeSec,
    std::function<void(bool success, const std::wstring& outputPath, const std::string& errorMsg)> onComplete
) {
    std::thread([this, inputPath, timeSec, onComplete]() {
        if (m_ffmpegPath.empty() || !fs::exists(m_ffmpegPath) || !fs::exists(inputPath)) {
            if (onComplete) onComplete(false, L"", "FFmpeg or input file not found.");
            return;
        }

        std::wstring outPng = GenerateDefaultOutputPath(inputPath, L"_frame", L".png");
        std::wostringstream cmd;
        cmd << L"\"" << m_ffmpegPath << L"\" -hide_banner -v error -ss "
            << std::fixed << std::setprecision(3) << timeSec
            << L" -i \"" << inputPath << L"\" -frames:v 1 -q:v 2 -y \"" << outPng << L"\"";

        std::string err = RunHiddenCommandOutput(cmd.str());
        if (fs::exists(outPng)) {
            if (onComplete) onComplete(true, outPng, "");
        } else {
            if (onComplete) onComplete(false, L"", err.empty() ? "Failed to capture frame." : err);
        }
    }).detach();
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
