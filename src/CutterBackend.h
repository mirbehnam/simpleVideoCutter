#pragma once
#include <string>
#include <functional>
#include <thread>
#include <atomic>
#include <windows.h>

struct CutRequest {
    std::wstring inputPath;
    double startTime = 0.0;
    double endTime = 0.0;
    std::wstring suffix = L"_cut";
    std::wstring customOutputPath;
    bool exactCut = true;
};

struct CutProgress {
    double percent = 0.0;
    double currentTime = 0.0;
    std::string message;
};

class CutterBackend {
public:
    CutterBackend();
    ~CutterBackend();

    std::wstring SelectVideoFileDialog(HWND parentHwnd);
    std::wstring SelectSaveFileDialog(HWND parentHwnd, const std::wstring& defaultFilename);
    std::wstring PreparePlayablePath(const std::wstring& originalPath);
    
    std::wstring GenerateDefaultOutputPath(const std::wstring& inputPath, const std::wstring& suffix);
    
    bool StartLosslessCut(
        const CutRequest& request,
        std::function<void(double percent, const std::string& status)> onProgress,
        std::function<void(bool success, const std::wstring& outputPath, const std::string& errorMsg)> onComplete
    );

    void CancelCurrentCut();

    bool OpenFileInDefaultPlayer(const std::wstring& filePath);
    bool RevealInExplorer(const std::wstring& filePath);

    std::wstring GetFFmpegPath() const;
    std::wstring GetFFprobePath() const;

private:
    std::wstring m_appDir;
    std::wstring m_ffmpegPath;
    std::wstring m_ffprobePath;
    std::atomic<bool> m_isCutting{false};
    std::atomic<bool> m_cancelRequested{false};
    HANDLE m_currentProcess{nullptr};
};
