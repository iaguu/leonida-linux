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
#include <string>
#include <thread>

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
using LPCVOID = const void*;
using PTP_CALLBACK_INSTANCE = void*;
using PTP_SIMPLE_CALLBACK = void(CALLBACK*)(PTP_CALLBACK_INSTANCE, PVOID);
inline BOOL TrySubmitThreadpoolCallback(PTP_SIMPLE_CALLBACK cb, PVOID ctx, void*) {
    if (!cb) return 0;
    std::thread([cb, ctx]() { cb(nullptr, ctx); }).detach();
    return 1;
}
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
inline constexpr bool SUCCEEDED(HRESULT hr) { return hr >= 0; }
inline constexpr bool FAILED(HRESULT hr) { return hr < 0; }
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


#ifndef _ReturnAddress
#define _ReturnAddress() __builtin_return_address(0)
#endif
#ifndef _AddressOfReturnAddress
#define _AddressOfReturnAddress() __builtin_frame_address(0)
#endif

using DWORD_PTR = uintptr_t;
using ULONG_PTR = uintptr_t;
using UINT_PTR = uintptr_t;
using LONG_PTR = intptr_t;
using WORD = uint16_t;
using INTERNET_PORT = uint16_t;
using HINTERNET = void*;
using LPURL_COMPONENTS = void*;

inline constexpr HRESULT E_NOTIMPL = static_cast<HRESULT>(0x80004001u);
inline constexpr HRESULT E_POINTER = static_cast<HRESULT>(0x80004003u);

inline constexpr DWORD ERROR_INSUFFICIENT_BUFFER = 122;
inline constexpr DWORD ERROR_PROC_NOT_FOUND = 127;
inline constexpr DWORD CP_UTF8 = 65001;

inline constexpr DWORD WINHTTP_FLAG_ASYNC = 0x10000000u;
inline constexpr DWORD API_SEND_REQUEST = 5;
inline constexpr DWORD WINHTTP_HANDLE_TYPE_SESSION = 1;
inline constexpr DWORD WINHTTP_HANDLE_TYPE_CONNECT = 2;
inline constexpr DWORD WINHTTP_HANDLE_TYPE_REQUEST = 3;
inline constexpr DWORD WINHTTP_OPTION_HANDLE_TYPE = 9;
inline constexpr DWORD WINHTTP_OPTION_CONTEXT_VALUE = 45;
inline constexpr DWORD WINHTTP_CALLBACK_STATUS_HANDLE_CREATED = 0x00000400u;
inline constexpr DWORD WINHTTP_CALLBACK_STATUS_HANDLE_CLOSING = 0x00000800u;
inline constexpr DWORD WINHTTP_CALLBACK_STATUS_REQUEST_ERROR = 0x00200000u;
inline constexpr DWORD WINHTTP_CALLBACK_FLAG_ALL_NOTIFICATIONS = 0xffffffffu;

inline constexpr DWORD ERROR_WINHTTP_BASE = 12000;
inline constexpr DWORD ERROR_WINHTTP_INVALID_OPTION = ERROR_WINHTTP_BASE + 9;
inline constexpr DWORD ERROR_WINHTTP_OPERATION_CANCELLED = ERROR_WINHTTP_BASE + 17;
inline constexpr DWORD ERROR_WINHTTP_INCORRECT_HANDLE_TYPE = ERROR_WINHTTP_BASE + 18;
inline constexpr DWORD ERROR_WINHTTP_INCORRECT_HANDLE_STATE = ERROR_WINHTTP_BASE + 19;
inline constexpr DWORD ERROR_WINHTTP_CANNOT_CONNECT = ERROR_WINHTTP_BASE + 29;

struct WINHTTP_ASYNC_RESULT {
    DWORD_PTR dwResult;
    DWORD dwError;
};

using WINHTTP_STATUS_CALLBACK = void(CALLBACK*)(HINTERNET, DWORD_PTR, DWORD, LPVOID, DWORD);
#define WINHTTP_INVALID_STATUS_CALLBACK (reinterpret_cast<WINHTTP_STATUS_CALLBACK>(-1))

inline thread_local DWORD g_linux_last_error = 0;
inline void SetLastError(DWORD err) { g_linux_last_error = err; }
inline DWORD GetLastError() { return g_linux_last_error; }

inline int WideCharToMultiByte(UINT, DWORD, LPCWSTR src, int src_len, LPSTR dst, int dst_len, LPCSTR, BOOL*) {
    if (!src) return 0;
    const size_t n = (src_len < 0) ? (std::wcslen(src) + 1) : static_cast<size_t>(src_len);
    std::string out;
    out.reserve(n);
    for (size_t i = 0; i < n; ++i) {
        const uint32_t cp = static_cast<uint32_t>(src[i]);
        if (cp < 0x80u) {
            out.push_back(static_cast<char>(cp));
        } else if (cp < 0x800u) {
            out.push_back(static_cast<char>(0xC0u | (cp >> 6)));
            out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
        } else if (cp < 0x10000u) {
            out.push_back(static_cast<char>(0xE0u | (cp >> 12)));
            out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
            out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
        } else {
            out.push_back(static_cast<char>(0xF0u | (cp >> 18)));
            out.push_back(static_cast<char>(0x80u | ((cp >> 12) & 0x3Fu)));
            out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
            out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
        }
    }
    if (!dst || dst_len == 0) return static_cast<int>(out.size());
    if (static_cast<size_t>(dst_len) < out.size()) {
        SetLastError(ERROR_INSUFFICIENT_BUFFER);
        return 0;
    }
    std::memcpy(dst, out.data(), out.size());
    return static_cast<int>(out.size());
}


enum DXGI_FORMAT : uint32_t {
    DXGI_FORMAT_UNKNOWN = 0,
    DXGI_FORMAT_R32G32B32A32_TYPELESS = 1,
    DXGI_FORMAT_R32G32B32A32_FLOAT = 2,
    DXGI_FORMAT_R32G32B32A32_UINT = 3,
    DXGI_FORMAT_R32G32B32A32_SINT = 4,
    DXGI_FORMAT_R16G16B16A16_TYPELESS = 9,
    DXGI_FORMAT_R32G32_SINT = 18,
    DXGI_FORMAT_R10G10B10A2_TYPELESS = 23,
    DXGI_FORMAT_R8G8B8A8_UNORM = 28,
    DXGI_FORMAT_R32_SINT = 43,
    DXGI_FORMAT_R8G8_TYPELESS = 48,
    DXGI_FORMAT_R16_SINT = 59,
    DXGI_FORMAT_R8_TYPELESS = 60,
    DXGI_FORMAT_A8_UNORM = 65,
    DXGI_FORMAT_R9G9B9E5_SHAREDEXP = 67,
    DXGI_FORMAT_BC1_TYPELESS = 70,
    DXGI_FORMAT_BC1_UNORM = 71,
    DXGI_FORMAT_BC1_UNORM_SRGB = 72,
    DXGI_FORMAT_BC2_TYPELESS = 73,
    DXGI_FORMAT_BC3_UNORM_SRGB = 78,
    DXGI_FORMAT_BC4_TYPELESS = 79,
    DXGI_FORMAT_BC4_SNORM = 81,
    DXGI_FORMAT_BC5_TYPELESS = 82,
    DXGI_FORMAT_BC5_SNORM = 84,
    DXGI_FORMAT_B5G6R5_UNORM = 85,
    DXGI_FORMAT_B5G5R5A1_UNORM = 86,
    DXGI_FORMAT_B8G8R8A8_UNORM = 87,
    DXGI_FORMAT_B8G8R8X8_UNORM_SRGB = 93,
    DXGI_FORMAT_BC6H_TYPELESS = 94,
    DXGI_FORMAT_BC7_UNORM_SRGB = 99,
    DXGI_FORMAT_B4G4R4A4_UNORM = 115,
};

#endif  // _WIN32
