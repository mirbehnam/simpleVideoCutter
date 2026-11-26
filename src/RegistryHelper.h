#pragma once
#include <windows.h>
#include <shlobj.h>
#include <string>
#include <vector>

namespace RegistryHelper {
    inline void SetRegString(HKEY root, const std::wstring& subKey, const wchar_t* valueName, const std::wstring& data) {
        HKEY hKey = NULL;
        if (RegCreateKeyExW(root, subKey.c_str(), 0, NULL, REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hKey, NULL) == ERROR_SUCCESS) {
            RegSetValueExW(hKey, valueName, 0, REG_SZ, (const BYTE*)data.c_str(), (DWORD)((data.size() + 1) * sizeof(wchar_t)));
            RegCloseKey(hKey);
        }
    }

    inline bool RegisterContextMenu(const std::wstring& exePath) {
        std::wstring appName = L"Simple Video Cutter";
        std::wstring menuText = L"Open with Simple Video Cutter";
        std::wstring cmdText = L"\"" + exePath + L"\" \"%1\"";
        std::wstring iconText = L"\"" + exePath + L"\",0";

        std::vector<std::wstring> exts = {
            L".mp4", L".mkv", L".mov", L".avi", L".webm", L".ts", L".m4v", L".flv", L".wmv", L".mpg", L".mpeg"
        };

        // 1. Register Application under HKCU\Software\Classes\Applications\SimpleVideoCutter.exe
        std::wstring appBase = L"Software\\Classes\\Applications\\SimpleVideoCutter.exe";
        SetRegString(HKEY_CURRENT_USER, appBase, L"FriendlyAppName", appName);
        SetRegString(HKEY_CURRENT_USER, appBase + L"\\DefaultIcon", NULL, iconText);
        SetRegString(HKEY_CURRENT_USER, appBase + L"\\shell\\open", NULL, menuText);
        SetRegString(HKEY_CURRENT_USER, appBase + L"\\shell\\open", L"FriendlyAppName", appName);
        SetRegString(HKEY_CURRENT_USER, appBase + L"\\shell\\open\\command", NULL, cmdText);

        HKEY hSupp = NULL;
        if (RegCreateKeyExW(HKEY_CURRENT_USER, (appBase + L"\\SupportedTypes").c_str(), 0, NULL, REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hSupp, NULL) == ERROR_SUCCESS) {
            for (const auto& ext : exts) {
                RegSetValueExW(hSupp, ext.c_str(), 0, REG_SZ, (const BYTE*)L"", sizeof(wchar_t));
            }
            RegCloseKey(hSupp);
        }

        // 2. Register ProgID for OpenWithProgids
        std::wstring progId = L"SimpleVideoCutter.Video";
        SetRegString(HKEY_CURRENT_USER, L"Software\\Classes\\" + progId, NULL, L"Video File (Simple Video Cutter)");
        SetRegString(HKEY_CURRENT_USER, L"Software\\Classes\\" + progId, L"FriendlyTypeName", appName);
        SetRegString(HKEY_CURRENT_USER, L"Software\\Classes\\" + progId + L"\\DefaultIcon", NULL, iconText);
        SetRegString(HKEY_CURRENT_USER, L"Software\\Classes\\" + progId + L"\\shell\\open\\command", NULL, cmdText);

        // 3. Official Windows RegisteredApplications + Capabilities (makes it appear reliably in Windows 11 "Open with")
        std::wstring capBase = L"Software\\SimpleVideoCutter\\Capabilities";
        SetRegString(HKEY_CURRENT_USER, capBase, L"ApplicationName", appName);
        SetRegString(HKEY_CURRENT_USER, capBase, L"ApplicationDescription", L"Fast frame-accurate video cutter & trimmer");
        for (const auto& ext : exts) {
            SetRegString(HKEY_CURRENT_USER, capBase + L"\\FileAssociations", ext.c_str(), progId);
        }
        SetRegString(HKEY_CURRENT_USER, L"Software\\RegisteredApplications", L"SimpleVideoCutter", capBase);

        // 4. Add to OpenWithList & OpenWithProgids for each video extension
        for (const auto& ext : exts) {
            HKEY hOwl = NULL;
            if (RegCreateKeyExW(HKEY_CURRENT_USER, (L"Software\\Classes\\" + ext + L"\\OpenWithList\\SimpleVideoCutter.exe").c_str(), 0, NULL, REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hOwl, NULL) == ERROR_SUCCESS) {
                RegCloseKey(hOwl);
            }
            SetRegString(HKEY_CURRENT_USER, L"Software\\Classes\\" + ext + L"\\OpenWithProgids", progId.c_str(), L"");
        }

        // 5. Classic Right-Click Context Menu Verbs
        const std::wstring subKeys[] = {
            L"Software\\Classes\\SystemFileAssociations\\video\\shell\\VideoCutter",
            L"Software\\Classes\\SystemFileAssociations\\.mp4\\shell\\VideoCutter",
            L"Software\\Classes\\*\\shell\\VideoCutter"
        };

        for (const auto& keyPath : subKeys) {
            SetRegString(HKEY_CURRENT_USER, keyPath, NULL, menuText);
            SetRegString(HKEY_CURRENT_USER, keyPath, L"Icon", iconText);
            SetRegString(HKEY_CURRENT_USER, keyPath + L"\\command", NULL, cmdText);
        }

        SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, NULL, NULL);
        return true;
    }

    inline std::wstring GetInstalledLanguage() {
        HKEY hKey = NULL;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\SimpleVideoCutter", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
            wchar_t buf[32] = {0};
            DWORD bufSize = sizeof(buf);
            DWORD type = 0;
            if (RegQueryValueExW(hKey, L"Language", NULL, &type, (LPBYTE)buf, &bufSize) == ERROR_SUCCESS && type == REG_SZ) {
                RegCloseKey(hKey);
                return std::wstring(buf);
            }
            RegCloseKey(hKey);
        }
        return L"";
    }
}
