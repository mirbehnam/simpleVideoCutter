#pragma once
#include <windows.h>
#include <shlobj.h>
#include <string>
#include <vector>

namespace RegistryHelper {
    inline bool RegisterContextMenu(const std::wstring& exePath) {
        std::wstring menuText = L"Open with Video Cutter";
        std::wstring cmdText = L"\"" + exePath + L"\" \"%1\"";
        std::wstring iconText = L"\"" + exePath + L"\",0";

        // 1. Register in Application Open With List
        HKEY hAppKey = NULL;
        if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\Classes\\Applications\\SimpleVideoCutter.exe", 0, NULL, REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hAppKey, NULL) == ERROR_SUCCESS) {
            std::wstring friendlyName = L"Video Cutter";
            RegSetValueExW(hAppKey, L"FriendlyAppName", 0, REG_SZ, (const BYTE*)friendlyName.c_str(), (DWORD)((friendlyName.size() + 1) * sizeof(wchar_t)));
            
            HKEY hAppCmd = NULL;
            if (RegCreateKeyExW(hAppKey, L"shell\\open\\command", 0, NULL, REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hAppCmd, NULL) == ERROR_SUCCESS) {
                RegSetValueExW(hAppCmd, NULL, 0, REG_SZ, (const BYTE*)cmdText.c_str(), (DWORD)((cmdText.size() + 1) * sizeof(wchar_t)));
                RegCloseKey(hAppCmd);
            }

            HKEY hSupp = NULL;
            if (RegCreateKeyExW(hAppKey, L"SupportedTypes", 0, NULL, REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hSupp, NULL) == ERROR_SUCCESS) {
                std::vector<std::wstring> exts = { L".mp4", L".mkv", L".mov", L".avi", L".webm", L".ts", L".m4v", L".flv", L".wmv" };
                for (const auto& ext : exts) {
                    RegSetValueExW(hSupp, ext.c_str(), 0, REG_SZ, (const BYTE*)L"", sizeof(wchar_t));
                }
                RegCloseKey(hSupp);
            }
            RegCloseKey(hAppKey);
        }

        // 2. Associate with video extensions in OpenWithList
        std::vector<std::wstring> exts = { L".mp4", L".mkv", L".mov", L".avi", L".webm", L".ts", L".m4v", L".flv" };
        for (const auto& ext : exts) {
            std::wstring owlPath = L"Software\\Classes\\" + ext + L"\\OpenWithList\\SimpleVideoCutter.exe";
            HKEY hOwl = NULL;
            if (RegCreateKeyExW(HKEY_CURRENT_USER, owlPath.c_str(), 0, NULL, REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hOwl, NULL) == ERROR_SUCCESS) {
                RegCloseKey(hOwl);
            }
        }

        // 3. Register Context Menu Verbs
        const std::wstring subKeys[] = {
            L"Software\\Classes\\SystemFileAssociations\\video\\shell\\VideoCutter",
            L"Software\\Classes\\SystemFileAssociations\\.mp4\\shell\\VideoCutter",
            L"Software\\Classes\\*\\shell\\VideoCutter"
        };

        for (const auto& keyPath : subKeys) {
            HKEY hKey = NULL;
            if (RegCreateKeyExW(HKEY_CURRENT_USER, keyPath.c_str(), 0, NULL, REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hKey, NULL) == ERROR_SUCCESS) {
                RegSetValueExW(hKey, NULL, 0, REG_SZ, (const BYTE*)menuText.c_str(), (DWORD)((menuText.size() + 1) * sizeof(wchar_t)));
                RegSetValueExW(hKey, L"Icon", 0, REG_SZ, (const BYTE*)iconText.c_str(), (DWORD)((iconText.size() + 1) * sizeof(wchar_t)));

                HKEY hCmdKey = NULL;
                if (RegCreateKeyExW(hKey, L"command", 0, NULL, REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hCmdKey, NULL) == ERROR_SUCCESS) {
                    RegSetValueExW(hCmdKey, NULL, 0, REG_SZ, (const BYTE*)cmdText.c_str(), (DWORD)((cmdText.size() + 1) * sizeof(wchar_t)));
                    RegCloseKey(hCmdKey);
                }
                RegCloseKey(hKey);
            }
        }

        // Notify Windows Explorer of association changes
        SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, NULL, NULL);

        return true;
    }
}
