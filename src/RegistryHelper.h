#pragma once
#include <windows.h>
#include <string>

namespace RegistryHelper {
    inline bool RegisterContextMenu(const std::wstring& exePath) {
        // Register under HKCU\Software\Classes\SystemFileAssociations\video\shell\SimpleVideoCutter
        // and HKCU\Software\Classes\*\shell\SimpleVideoCutter
        const std::wstring subKeys[] = {
            L"Software\\Classes\\SystemFileAssociations\\video\\shell\\SimpleVideoCutter",
            L"Software\\Classes\\*\\shell\\SimpleVideoCutter"
        };

        std::wstring menuText = L"Open with Simple Video Cutter";
        std::wstring cmdText = L"\"" + exePath + L"\" \"%1\"";
        std::wstring iconText = L"\"" + exePath + L"\",0";

        for (const auto& keyPath : subKeys) {
            HKEY hKey = NULL;
            LONG res = RegCreateKeyExW(
                HKEY_CURRENT_USER,
                keyPath.c_str(),
                0, NULL, REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hKey, NULL
            );

            if (res == ERROR_SUCCESS) {
                RegSetValueExW(hKey, NULL, 0, REG_SZ, (const BYTE*)menuText.c_str(), (DWORD)((menuText.size() + 1) * sizeof(wchar_t)));
                RegSetValueExW(hKey, L"Icon", 0, REG_SZ, (const BYTE*)iconText.c_str(), (DWORD)((iconText.size() + 1) * sizeof(wchar_t)));

                HKEY hCmdKey = NULL;
                LONG cmdRes = RegCreateKeyExW(
                    hKey,
                    L"command",
                    0, NULL, REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hCmdKey, NULL
                );

                if (cmdRes == ERROR_SUCCESS) {
                    RegSetValueExW(hCmdKey, NULL, 0, REG_SZ, (const BYTE*)cmdText.c_str(), (DWORD)((cmdText.size() + 1) * sizeof(wchar_t)));
                    RegCloseKey(hCmdKey);
                }
                RegCloseKey(hKey);
            }
        }
        return true;
    }

    inline bool UnregisterContextMenu() {
        const std::wstring subKeys[] = {
            L"Software\\Classes\\SystemFileAssociations\\video\\shell\\SimpleVideoCutter\\command",
            L"Software\\Classes\\SystemFileAssociations\\video\\shell\\SimpleVideoCutter",
            L"Software\\Classes\\*\\shell\\SimpleVideoCutter\\command",
            L"Software\\Classes\\*\\shell\\SimpleVideoCutter"
        };

        for (const auto& keyPath : subKeys) {
            RegDeleteKeyW(HKEY_CURRENT_USER, keyPath.c_str());
        }
        return true;
    }

    inline bool IsContextMenuRegistered() {
        HKEY hKey = NULL;
        LONG res = RegOpenKeyExW(
            HKEY_CURRENT_USER,
            L"Software\\Classes\\SystemFileAssociations\\video\\shell\\SimpleVideoCutter\\command",
            0, KEY_READ, &hKey
        );
        if (res == ERROR_SUCCESS) {
            RegCloseKey(hKey);
            return true;
        }
        return false;
    }
}
