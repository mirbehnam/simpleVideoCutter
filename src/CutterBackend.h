#pragma once
#include <string>
#include <vector>
#include <functional>
#include <thread>
#include <atomic>
#include <windows.h>

struct CutSegment {
    double startTime = 0.0;
    double endTime = 0.0;
    std::wstring label;
};

struct CutRequest {
    std::wstring inputPath;
    double startTime = 0.0;
    double endTime = 0.0;
    std::wstring suffix = L"_cut";
    std::wstring customOutputPath;
    bool muteAudio = false;
    bool audioOnly = false;
    bool exportGif = false;
    int crf = 18;
};

struct MergeRequest {
    std::wstring inputPath;
    std::vector<CutSegment> segments;
    std::wstring suffix = L"_merged";
    std::wstring customOutputPath;
    bool muteAudio = false;
    int crf = 18;
};

struct VideoMetadata {
    bool success = false;
    uint64_t fileSizeBytes = 0;
    double duration = 0.0;
    int width = 0;
    int height = 0;
    std::string videoCodec;
    std::string audioCodec;
    std::string fps;
    long long bitrate = 0;
};

class CutterBackend {
public:
    CutterBackend();
    ~CutterBackend();

    std::wstring SelectVideoFileDialog(HWND parentHwnd);
    std::wstring SelectSaveFileDialog(HWND parentHwnd, const std::wstring& defaultFilename);
    std::wstring PreparePlayablePath(const std::wstring& originalPath);

    std::wstring GenerateDefaultOutputPath(
        const std::wstring& inputPath,
        const std::wstring& suffix,
        const std::wstring& overrideExt = L""
    );

    void GetVideoMetadataAsync(
        const std::wstring& inputPath,
        std::function<void(const VideoMetadata& meta)> onComplete
    );

    bool StartCut(
        const CutRequest& request,
        std::function<void(double percent, const std::string& status)> onProgress,
        std::function<void(bool success, const std::wstring& outputPath, const std::string& errorMsg)> onComplete
    );

    bool StartMergeCut(
        const MergeRequest& request,
        std::function<void(double percent, const std::string& status)> onProgress,
        std::function<void(bool success, const std::wstring& outputPath, const std::string& errorMsg)> onComplete
    );

    void CaptureFrameAsync(
        const std::wstring& inputPath,
        double timeSec,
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
