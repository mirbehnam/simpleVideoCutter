#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <dwmapi.h>
#include <wrl/client.h>
#include <wrl/event.h>
#include <filesystem>
#include <iostream>
#include <string>
#include <sstream>
#include <mutex>
#include <vector>

#include "WebView2.h"
#include "CutterBackend.h"
#include "json_helper.h"
#include "RegistryHelper.h"

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "oleaut32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "dwmapi.lib")

using namespace Microsoft::WRL;
namespace fs = std::filesystem;

#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif

// Global Application State
static HWND g_hWnd = nullptr;
static ComPtr<ICoreWebView2Controller> g_controller = nullptr;
static ComPtr<ICoreWebView2> g_webview = nullptr;
static CutterBackend g_cutter;
static std::wstring g_appDir;
static std::wstring g_initialVideoPath;

static std::wstring GetModuleDir() {
    wchar_t buffer[MAX_PATH];
    GetModuleFileNameW(NULL, buffer, MAX_PATH);
    fs::path p(buffer);
    return p.parent_path().wstring();
}

static std::wstring Utf8ToUtf16(const std::string& str) {
    if (str.empty()) return std::wstring();
    int size = MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), NULL, 0);
    std::wstring wstr(size, 0);
    MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), &wstr[0], size);
    return wstr;
}

static std::string Utf16ToUtf8(const std::wstring& wstr) {
    if (wstr.empty()) return std::string();
    int size = WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), NULL, 0, NULL, NULL);
    std::string str(size, 0);
    WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), &str[0], size, NULL, NULL);
    return str;
}

#define WM_APP_DISPATCH_JSON (WM_APP + 42)

static std::mutex g_msgLock;
static std::vector<std::string> g_pendingJsonMessages;

static void PostJsonToWebview(const std::string& jsonStr) {
    {
        std::lock_guard<std::mutex> lock(g_msgLock);
        g_pendingJsonMessages.push_back(jsonStr);
    }
    if (g_hWnd) {
        PostMessageW(g_hWnd, WM_APP_DISPATCH_JSON, 0, 0);
    }
}

// Handle messages received from JavaScript
static void HandleWebMessage(const std::wstring& messageRaw) {
    std::string msg = Utf16ToUtf8(messageRaw);
    std::string action = JsonHelper::getString(msg, "action");

    if (action == "select_file") {
        std::wstring path = g_cutter.SelectVideoFileDialog(g_hWnd);
        if (!path.empty()) {
            std::wstring playable = g_cutter.PreparePlayablePath(path);
            std::string u8Path = Utf16ToUtf8(path);
            std::string u8Playable = Utf16ToUtf8(playable);
            std::ostringstream json;
            json << "{\"action\":\"file_selected\",\"filePath\":\"" << JsonHelper::escape(u8Path)
                 << "\",\"playablePath\":\"" << JsonHelper::escape(u8Playable) << "\"}";
            PostJsonToWebview(json.str());
        }
    }
    else if (action == "browse_save_path") {
        std::string defName = JsonHelper::getString(msg, "defaultFilename");
        std::wstring path = g_cutter.SelectSaveFileDialog(g_hWnd, Utf8ToUtf16(defName));
        if (!path.empty()) {
            std::string u8Path = Utf16ToUtf8(path);
            std::ostringstream json;
            json << "{\"action\":\"save_path_selected\",\"filePath\":\"" << JsonHelper::escape(u8Path) << "\"}";
            PostJsonToWebview(json.str());
        }
    }
    else if (action == "get_metadata") {
        std::wstring path = Utf8ToUtf16(JsonHelper::getString(msg, "inputPath"));
        g_cutter.GetVideoMetadataAsync(path, [](const VideoMetadata& meta) {
            std::ostringstream json;
            json << "{\"action\":\"metadata_loaded\",\"success\":" << (meta.success ? "true" : "false")
                 << ",\"fileSizeBytes\":" << meta.fileSizeBytes
                 << ",\"duration\":" << meta.duration
                 << ",\"width\":" << meta.width
                 << ",\"height\":" << meta.height
                 << ",\"bitrate\":" << meta.bitrate
                 << ",\"videoCodec\":\"" << JsonHelper::escape(meta.videoCodec) << "\""
                 << ",\"audioCodec\":\"" << JsonHelper::escape(meta.audioCodec) << "\""
                 << ",\"fps\":\"" << JsonHelper::escape(meta.fps) << "\"}";
            PostJsonToWebview(json.str());
        });
    }
    else if (action == "capture_frame") {
        std::wstring path = Utf8ToUtf16(JsonHelper::getString(msg, "inputPath"));
        double timeSec = JsonHelper::getDouble(msg, "timeSec", 0.0);
        g_cutter.CaptureFrameAsync(path, timeSec, [](bool success, const std::wstring& outPath, const std::string& err) {
            if (success) {
                std::ostringstream json;
                json << "{\"action\":\"frame_captured\",\"outputPath\":\"" << JsonHelper::escape(Utf16ToUtf8(outPath)) << "\"}";
                PostJsonToWebview(json.str());
            } else {
                std::ostringstream json;
                json << "{\"action\":\"cut_error\",\"error\":\"" << JsonHelper::escape(err) << "\"}";
                PostJsonToWebview(json.str());
            }
        });
    }
    else if (action == "cut_video") {
        CutRequest req;
        req.inputPath = Utf8ToUtf16(JsonHelper::getString(msg, "inputPath"));
        req.startTime = JsonHelper::getDouble(msg, "startTime", 0.0);
        req.endTime = JsonHelper::getDouble(msg, "endTime", 0.0);
        std::string sfx = JsonHelper::getString(msg, "suffix");
        req.suffix = sfx.empty() ? L"_cut" : Utf8ToUtf16(sfx);
        std::string customOut = JsonHelper::getString(msg, "customOutputPath");
        req.customOutputPath = customOut.empty() ? L"" : Utf8ToUtf16(customOut);
        req.muteAudio = JsonHelper::getBool(msg, "muteAudio", false);
        req.audioOnly = JsonHelper::getBool(msg, "audioOnly", false);
        req.exportGif = JsonHelper::getBool(msg, "exportGif", false);
        req.crf = JsonHelper::getInt(msg, "crf", 18);

        g_cutter.StartCut(
            req,
            [](double percent, const std::string& status) {
                std::ostringstream json;
                json << "{\"action\":\"cut_progress\",\"percent\":" << percent
                     << ",\"status\":\"" << JsonHelper::escape(status) << "\"}";
                PostJsonToWebview(json.str());
            },
            [](bool success, const std::wstring& outPath, const std::string& err) {
                if (success) {
                    std::string u8Out = Utf16ToUtf8(outPath);
                    std::ostringstream json;
                    json << "{\"action\":\"cut_complete\",\"outputPath\":\""
                         << JsonHelper::escape(u8Out) << "\"}";
                    PostJsonToWebview(json.str());
                } else {
                    std::ostringstream json;
                    json << "{\"action\":\"cut_error\",\"error\":\""
                         << JsonHelper::escape(err) << "\"}";
                    PostJsonToWebview(json.str());
                }
            }
        );
    }
    else if (action == "merge_segments") {
        MergeRequest req;
        req.inputPath = Utf8ToUtf16(JsonHelper::getString(msg, "inputPath"));
        std::string sfx = JsonHelper::getString(msg, "suffix");
        req.suffix = sfx.empty() ? L"_merged" : Utf8ToUtf16(sfx);
        std::string customOut = JsonHelper::getString(msg, "customOutputPath");
        req.customOutputPath = customOut.empty() ? L"" : Utf8ToUtf16(customOut);
        req.muteAudio = JsonHelper::getBool(msg, "muteAudio", false);
        req.crf = JsonHelper::getInt(msg, "crf", 18);

        size_t segPos = msg.find("\"segments\"");
        if (segPos != std::string::npos) {
            size_t pos = segPos;
            while ((pos = msg.find('{', pos)) != std::string::npos) {
                size_t endBrace = msg.find('}', pos);
                if (endBrace == std::string::npos) break;
                std::string obj = msg.substr(pos, endBrace - pos + 1);
                CutSegment seg;
                seg.startTime = JsonHelper::getDouble(obj, "start", -1.0);
                seg.endTime = JsonHelper::getDouble(obj, "end", -1.0);
                if (seg.startTime >= 0.0 && seg.endTime > seg.startTime) {
                    req.segments.push_back(seg);
                }
                pos = endBrace + 1;
            }
        }

        g_cutter.StartMergeCut(
            req,
            [](double percent, const std::string& status) {
                std::ostringstream json;
                json << "{\"action\":\"cut_progress\",\"percent\":" << percent
                     << ",\"status\":\"" << JsonHelper::escape(status) << "\"}";
                PostJsonToWebview(json.str());
            },
            [](bool success, const std::wstring& outPath, const std::string& err) {
                if (success) {
                    std::ostringstream json;
                    json << "{\"action\":\"cut_complete\",\"outputPath\":\""
                         << JsonHelper::escape(Utf16ToUtf8(outPath)) << "\"}";
                    PostJsonToWebview(json.str());
                } else {
                    std::ostringstream json;
                    json << "{\"action\":\"cut_error\",\"error\":\""
                         << JsonHelper::escape(err) << "\"}";
                    PostJsonToWebview(json.str());
                }
            }
        );
    }
    else if (action == "cancel_cut") {
        g_cutter.CancelCurrentCut();
    }
    else if (action == "open_file") {
        std::wstring p = Utf8ToUtf16(JsonHelper::getString(msg, "path"));
        g_cutter.OpenFileInDefaultPlayer(p);
    }
    else if (action == "open_folder") {
        std::wstring p = Utf8ToUtf16(JsonHelper::getString(msg, "path"));
        g_cutter.RevealInExplorer(p);
    }
}

// Window Procedure
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_APP_DISPATCH_JSON: {
        std::vector<std::string> msgs;
        {
            std::lock_guard<std::mutex> lock(g_msgLock);
            msgs.swap(g_pendingJsonMessages);
        }
        for (const auto& jsonStr : msgs) {
            if (g_webview) {
                std::wstring wJson = Utf8ToUtf16(jsonStr);
                g_webview->PostWebMessageAsJson(wJson.c_str());
            }
        }
        break;
    }

    case WM_SIZE:
        if (g_controller != nullptr) {
            RECT bounds;
            GetClientRect(hWnd, &bounds);
            g_controller->put_Bounds(bounds);
        }
        break;

    case WM_DROPFILES: {
        HDROP hDrop = reinterpret_cast<HDROP>(wParam);
        wchar_t droppedPath[MAX_PATH];
        if (DragQueryFileW(hDrop, 0, droppedPath, MAX_PATH) > 0) {
            std::wstring path(droppedPath);
            std::wstring playable = g_cutter.PreparePlayablePath(path);
            std::string u8Path = Utf16ToUtf8(path);
            std::string u8Playable = Utf16ToUtf8(playable);
            std::ostringstream json;
            json << "{\"action\":\"file_selected\",\"filePath\":\"" << JsonHelper::escape(u8Path)
                 << "\",\"playablePath\":\"" << JsonHelper::escape(u8Playable) << "\"}";
            PostJsonToWebview(json.str());
        }
        DragFinish(hDrop);
        break;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

// WinMain Entry Point
int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PWSTR pCmdLine, int nCmdShow) {
    UNREFERENCED_PARAMETER(hPrevInstance);

    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);

    g_appDir = GetModuleDir();

    // Auto-register Explorer Context Menu
    wchar_t exePath[MAX_PATH];
    GetModuleFileNameW(NULL, exePath, MAX_PATH);
    RegistryHelper::RegisterContextMenu(exePath);

    // Parse command line video path if launched via "Open with" or terminal
    std::wstring cmdLineStr(pCmdLine ? pCmdLine : L"");
    while (!cmdLineStr.empty() && (cmdLineStr.front() == L' ' || cmdLineStr.front() == L'"')) {
        cmdLineStr.erase(0, 1);
    }
    while (!cmdLineStr.empty() && (cmdLineStr.back() == L' ' || cmdLineStr.back() == L'"')) {
        cmdLineStr.pop_back();
    }
    if (!cmdLineStr.empty() && fs::exists(cmdLineStr)) {
        g_initialVideoPath = cmdLineStr;
    }

    // Register Window Class
    const wchar_t CLASS_NAME[] = L"SimpleVideoCutterWndClass";
    WNDCLASSEXW wcex = {};
    wcex.cbSize = sizeof(WNDCLASSEXW);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndProc;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIconW(hInstance, MAKEINTRESOURCEW(101));
    wcex.hIconSm = LoadIconW(hInstance, MAKEINTRESOURCEW(101));
    wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wcex.lpszClassName = CLASS_NAME;
    RegisterClassExW(&wcex);

    // Create Main Window with English Title
    g_hWnd = CreateWindowExW(
        WS_EX_ACCEPTFILES,
        CLASS_NAME,
        L"Simple Video Cutter - Fast Lossless Video Trimmer",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        1220, 840,
        NULL,
        NULL,
        hInstance,
        NULL
    );

    if (!g_hWnd) {
        return FALSE;
    }

    // Windows 11 Fluent Dark Mode
    BOOL useDarkMode = TRUE;
    DwmSetWindowAttribute(g_hWnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &useDarkMode, sizeof(useDarkMode));

    DragAcceptFiles(g_hWnd, TRUE);
    ShowWindow(g_hWnd, nCmdShow);
    UpdateWindow(g_hWnd);

    // Setup WebView2 User Data Directory in %TEMP%
    wchar_t tempPath[MAX_PATH];
    GetTempPathW(MAX_PATH, tempPath);
    std::wstring userDataFolder = std::wstring(tempPath) + L"SimpleVideoCutter_WebView2Data";

    // Initialize WebView2 Environment
    CreateCoreWebView2EnvironmentWithOptions(
        nullptr,
        userDataFolder.c_str(),
        nullptr,
        Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
            [hInstance](HRESULT result, ICoreWebView2Environment* env) -> HRESULT {
                if (FAILED(result) || !env) {
                    MessageBoxW(g_hWnd, L"Failed to initialize WebView2 Environment.", L"Error", MB_ICONERROR);
                    return result;
                }

                env->CreateCoreWebView2Controller(
                    g_hWnd,
                    Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                        [](HRESULT result, ICoreWebView2Controller* controller) -> HRESULT {
                            if (FAILED(result) || !controller) {
                                MessageBoxW(g_hWnd, L"Failed to create WebView2 Controller.", L"Error", MB_ICONERROR);
                                return result;
                            }

                            g_controller = controller;
                            g_controller->get_CoreWebView2(&g_webview);

                            // Setup bounds
                            RECT bounds;
                            GetClientRect(g_hWnd, &bounds);
                            g_controller->put_Bounds(bounds);

                            // Configure Settings
                            ComPtr<ICoreWebView2Settings> settings;
                            g_webview->get_Settings(&settings);
                            if (settings) {
                                settings->put_IsScriptEnabled(TRUE);
                                settings->put_AreDefaultScriptDialogsEnabled(TRUE);
                                settings->put_IsWebMessageEnabled(TRUE);
                            }

                            // Register WebMessage Handler
                            EventRegistrationToken token;
                            g_webview->add_WebMessageReceived(
                                Callback<ICoreWebView2WebMessageReceivedEventHandler>(
                                    [](ICoreWebView2* sender, ICoreWebView2WebMessageReceivedEventArgs* args) -> HRESULT {
                                        LPWSTR rawJson = nullptr;
                                        args->get_WebMessageAsJson(&rawJson);
                                        if (rawJson) {
                                            HandleWebMessage(rawJson);
                                            CoTaskMemFree(rawJson);
                                        }
                                        return S_OK;
                                    }
                                ).Get(),
                                &token
                            );

                            // Register NavigationCompleted Handler to apply Setup language & load initial video if passed
                            EventRegistrationToken navToken;
                            g_webview->add_NavigationCompleted(
                                Callback<ICoreWebView2NavigationCompletedEventHandler>(
                                    [](ICoreWebView2* sender, ICoreWebView2NavigationCompletedEventArgs* args) -> HRESULT {
                                        std::wstring regLang = RegistryHelper::GetInstalledLanguage();
                                        if (!regLang.empty()) {
                                            std::ostringstream langJson;
                                            langJson << "{\"action\":\"set_language\",\"language\":\""
                                                     << JsonHelper::escape(Utf16ToUtf8(regLang)) << "\"}";
                                            PostJsonToWebview(langJson.str());
                                        }
                                        if (!g_initialVideoPath.empty()) {
                                            std::wstring playable = g_cutter.PreparePlayablePath(g_initialVideoPath);
                                            std::string u8Path = Utf16ToUtf8(g_initialVideoPath);
                                            std::string u8Playable = Utf16ToUtf8(playable);
                                            std::ostringstream json;
                                            json << "{\"action\":\"file_selected\",\"filePath\":\"" << JsonHelper::escape(u8Path)
                                                 << "\",\"playablePath\":\"" << JsonHelper::escape(u8Playable) << "\"}";
                                            PostJsonToWebview(json.str());
                                        }
                                        return S_OK;
                                    }
                                ).Get(),
                                &navToken
                            );

                            // Navigate to ui/index.html
                            fs::path uiPath = fs::path(g_appDir) / "ui" / "index.html";
                            if (!fs::exists(uiPath)) {
                                uiPath = fs::current_path() / "ui" / "index.html";
                            }

                            std::wstring uiUri = L"file:///" + uiPath.wstring();
                            for (auto& c : uiUri) {
                                if (c == L'\\') c = L'/';
                            }
                            g_webview->Navigate(uiUri.c_str());

                            return S_OK;
                        }
                    ).Get()
                );
                return S_OK;
            }
        ).Get()
    );

    // Message Loop
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    CoUninitialize();
    return (int)msg.wParam;
}
