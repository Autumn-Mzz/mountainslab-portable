#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <cwctype>
#include <memory>
#include <string>

namespace m11::portable {

inline std::wstring ResolveExeDir() {
    wchar_t buf[MAX_PATH]{};
    DWORD n = ::GetModuleFileNameW(nullptr, buf, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return L"";
    std::wstring path(buf, n);
    size_t pos = path.find_last_of(L"\\/");
    return (pos == std::wstring::npos) ? L"" : path.substr(0, pos);
}

inline bool FileExistsW(const std::wstring& path) {
    if (path.empty()) return false;
    DWORD attr = ::GetFileAttributesW(path.c_str());
    return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

inline bool EnsureDirW(const std::wstring& dir) {
    if (dir.empty()) return false;
    DWORD attr = ::GetFileAttributesW(dir.c_str());
    if (attr != INVALID_FILE_ATTRIBUTES) {
        return (attr & FILE_ATTRIBUTE_DIRECTORY) != 0;
    }
    return ::CreateDirectoryW(dir.c_str(), nullptr) != FALSE || ::GetLastError() == ERROR_ALREADY_EXISTS;
}

inline std::wstring ResolveAssetsDir() {
    const std::wstring exeDir = ResolveExeDir();
    if (!exeDir.empty()) {
        std::wstring d1 = exeDir + L"\\assets";
        DWORD a1 = ::GetFileAttributesW(d1.c_str());
        if (a1 != INVALID_FILE_ATTRIBUTES && (a1 & FILE_ATTRIBUTE_DIRECTORY)) return d1;
        std::wstring d2 = exeDir + L"\\..\\assets";
        DWORD a2 = ::GetFileAttributesW(d2.c_str());
        if (a2 != INVALID_FILE_ATTRIBUTES && (a2 & FILE_ATTRIBUTE_DIRECTORY)) return d2;
        return d1;
    }
    return L"assets";
}

inline std::wstring ResolveAssetPath(const std::wstring& relPath) {
    const std::wstring exeDir = ResolveExeDir();
    if (!exeDir.empty()) {
        std::wstring p1 = exeDir + L"\\assets\\" + relPath;
        if (FileExistsW(p1)) return p1;
        std::wstring p2 = exeDir + L"\\..\\assets\\" + relPath;
        if (FileExistsW(p2)) return p2;
        return p1;
    }
    return L"assets\\" + relPath;
}

inline std::wstring ResolveSamplesDir() {
    const std::wstring exeDir = ResolveExeDir();
    if (!exeDir.empty()) {
        std::wstring p1 = exeDir + L"\\samples";
        DWORD a1 = ::GetFileAttributesW(p1.c_str());
        if (a1 != INVALID_FILE_ATTRIBUTES && (a1 & FILE_ATTRIBUTE_DIRECTORY)) return p1;
        std::wstring p2 = exeDir + L"\\..\\samples";
        DWORD a2 = ::GetFileAttributesW(p2.c_str());
        if (a2 != INVALID_FILE_ATTRIBUTES && (a2 & FILE_ATTRIBUTE_DIRECTORY)) return p2;
        return p1;
    }
    return L"samples";
}

// Legacy compatibility stub (external lead/twist DLL removed; pure C++17 engine used instead)
class PortableLead32Api {
public:
    FARPROC fncinit = nullptr;
    FARPROC fncpreparedataset = nullptr;
    FARPROC fnccalcampspec = nullptr;
    FARPROC fncdewobbledataset = nullptr;
    FARPROC fncfindpeaklist = nullptr;
    FARPROC fncgetautolead = nullptr;
    FARPROC fncgetlead36 = nullptr;
    FARPROC fncgetlead360 = nullptr;
    FARPROC fncgeterror = nullptr;

    bool Load(const std::wstring& = L"") {
        Unload();
        return false;
    }

    void Unload() {
        dllPath_.clear();
    }

    bool ready() const noexcept { return false; }
    int bound_count() const noexcept { return 0; }
    const std::wstring& dll_path() const noexcept { return dllPath_; }
    DWORD last_error() const noexcept { return ERROR_SUCCESS; }

private:
    std::wstring dllPath_;
};

} // namespace m11::portable
