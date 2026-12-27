// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "paths.hpp"
#include "types.hpp"
#include <shlobj.h>
#include <windows.h>

namespace mf {
inline string localData() {
    PWSTR location = nullptr;
    HRESULT result = SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &location);
    std::filesystem::path folder;
    if (SUCCEEDED(result) && location)
        folder = location;
    CoTaskMemFree(location);
    auto utf8 = folder.u8string();
    return string(reinterpret_cast<const char*>(utf8.data()), utf8.size());
}

inline bool replaceSave(const string& path, const string& data) {
    auto dest = nativePath(path);
    auto temp = dest;
    temp += L".tmp." + std::to_wstring(GetCurrentProcessId()) + L"." + std::to_wstring(GetTickCount64());
    HANDLE handle =
        CreateFileW(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (handle == INVALID_HANDLE_VALUE)
        return false;
    DWORD written = 0;
    bool ok = WriteFile(handle, data.data(), static_cast<DWORD>(data.size()), &written, nullptr) &&
              written == data.size() && FlushFileBuffers(handle);
    if (!CloseHandle(handle))
        ok = false;
    if (ok && MoveFileExW(temp.c_str(), dest.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        return true;
    DeleteFileW(temp.c_str());
    return false;
}
} // namespace mf
