// Minimal Win32/NT compatibility header for porting Leonida shims to Linux/POSIX.
// On Windows (_WIN32), this simply includes <windows.h> with zero overhead.
#pragma once

#ifdef _WIN32
#include <windows.h>
#else

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <mutex>
#include <shared_mutex>

#ifndef __stdcall
#define __stdcall
#endif
#ifndef WINAPI
#define WINAPI
#endif
#define BCRYPT_RNG_ALGORITHM L"RNG"
inline int _wcsicmp(const wchar_t* a, const wchar_t* b) { return wcscasecmp(a, b); }
#ifndef CALLBACK
#define CALLBACK
#endif

using BOOL = int;
using BOOLEAN = unsigned char;
using BYTE = uint8_t;
using UCHAR = unsigned char;
using PUCHAR = unsigned char*;
using LONG = int32_t;
using ULONG = uint32_t;
using DWORD = uint32_t;
using LPDWORD = DWORD*;
using LPBYTE = BYTE*;
using PVOID = void*;
using LPVOID = void*;
using LPCSTR = const char*;
using LPSTR = char*;
using LPCWSTR = const wchar_t*;
using LPWSTR = wchar_t*;
using HMODULE = void*;
using HKEY = void*;
using PHKEY = HKEY*;
using REGSAM = uint32_t;
using LSTATUS = int32_t;
using NTSTATUS = int32_t;

using BCRYPT_ALG_HANDLE = void*;

inline constexpr BOOL TRUE = 1;
inline constexpr BOOL FALSE = 0;

inline constexpr ULONG BCRYPT_USE_SYSTEM_PREFERRED_RNG = 0x00000002u;
inline constexpr DWORD LOAD_LIBRARY_SEARCH_SYSTEM32 = 0x00000800u;

#define HKEY_LOCAL_MACHINE (reinterpret_cast<HKEY>(static_cast<uintptr_t>(0x80000002u)))

inline constexpr LSTATUS ERROR_SUCCESS = 0;
inline constexpr LSTATUS ERROR_FILE_NOT_FOUND = 2;
inline constexpr LSTATUS ERROR_INVALID_HANDLE = 6;
inline constexpr LSTATUS ERROR_INVALID_PARAMETER = 87;
inline constexpr LSTATUS ERROR_CALL_NOT_IMPLEMENTED = 120;
inline constexpr LSTATUS ERROR_NOT_ENOUGH_MEMORY = 8;
inline constexpr LSTATUS ERROR_OUTOFMEMORY = 14;
inline constexpr LSTATUS ERROR_INVALID_NAME = 123;
inline constexpr LSTATUS ERROR_MORE_DATA = 234;
inline constexpr LSTATUS ERROR_NOT_FOUND = 1168;

using UINT = uint32_t;
using HRESULT = int32_t;
using PCWSTR = const wchar_t*;
using HWND = void*;
using HMENU = void*;
using HINSTANCE = void*;

struct RECT {
    LONG left;
    LONG top;
    LONG right;
    LONG bottom;
};

inline constexpr HRESULT S_OK = 0;
inline constexpr HRESULT E_INVALIDARG = static_cast<HRESULT>(0x80070057u);
inline constexpr HRESULT E_OUTOFMEMORY = static_cast<HRESULT>(0x8007000Eu);
inline constexpr HRESULT E_FAIL = static_cast<HRESULT>(0x80004005u);
inline constexpr HRESULT HRESULT_FROM_WIN32(DWORD x) {
    return static_cast<HRESULT>(x) <= 0 ? static_cast<HRESULT>(x)
                                        : static_cast<HRESULT>((x & 0x0000FFFFu) | (7u << 16) | 0x80000000u);
}

inline constexpr DWORD REG_DWORD = 4;
inline constexpr int CSTR_LESS_THAN = 1;
inline constexpr int CSTR_EQUAL = 2;
inline constexpr int CSTR_GREATER_THAN = 3;

struct SRWLOCK {
    std::shared_mutex mtx;
};
#define SRWLOCK_INIT {}

inline void AcquireSRWLockExclusive(SRWLOCK* lock) { lock->mtx.lock(); }
inline void ReleaseSRWLockExclusive(SRWLOCK* lock) { lock->mtx.unlock(); }
inline void AcquireSRWLockShared(SRWLOCK* lock) { lock->mtx.lock_shared(); }
inline void ReleaseSRWLockShared(SRWLOCK* lock) { lock->mtx.unlock_shared(); }

struct INIT_ONCE {
    std::mutex mtx;
    bool done = false;
};
using PINIT_ONCE = INIT_ONCE*;
#define INIT_ONCE_STATIC_INIT {}

using PINIT_ONCE_FN = BOOL(CALLBACK*)(PINIT_ONCE, PVOID, PVOID*);

inline BOOL InitOnceExecuteOnce(PINIT_ONCE init_once, PINIT_ONCE_FN fn, PVOID param, PVOID* ctx) {
    std::lock_guard<std::mutex> g(init_once->mtx);
    if (!init_once->done) {
        if (!fn(init_once, param, ctx)) return FALSE;
        init_once->done = true;
    }
    return TRUE;
}

inline DWORD GetEnvironmentVariableA(LPCSTR name, LPSTR buffer, DWORD size) {
    if (!name) return 0;
    const char* val = std::getenv(name);
    if (!val) return 0;
    const size_t len = std::strlen(val);
    if (!buffer || size == 0) return static_cast<DWORD>(len + 1);
    if (len >= size) return static_cast<DWORD>(len + 1);
    std::memcpy(buffer, val, len + 1);
    return static_cast<DWORD>(len);
}

inline int CompareStringOrdinal(LPCWSTR s1, int c1, LPCWSTR s2, int c2, BOOL ignore_case) {
    if (!s1 || !s2) return 0;
    const size_t n1 = (c1 < 0) ? std::wcslen(s1) : static_cast<size_t>(c1);
    const size_t n2 = (c2 < 0) ? std::wcslen(s2) : static_cast<size_t>(c2);
    const size_t n = (n1 < n2) ? n1 : n2;
    for (size_t i = 0; i < n; ++i) {
        wint_t a = s1[i];
        wint_t b = s2[i];
        if (ignore_case) {
            a = std::towlower(a);
            b = std::towlower(b);
        }
        if (a < b) return CSTR_LESS_THAN;
        if (a > b) return CSTR_GREATER_THAN;
    }
    if (n1 < n2) return CSTR_LESS_THAN;
    if (n1 > n2) return CSTR_GREATER_THAN;
    return CSTR_EQUAL;
}

inline HMODULE LoadLibraryExW(LPCWSTR, void*, DWORD) { return nullptr; }
inline void* GetProcAddress(HMODULE, LPCSTR) { return nullptr; }

#endif  // _WIN32
