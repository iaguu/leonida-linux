// Minimal Win32/NT compatibility header for porting Leonida shims to Linux/POSIX.
// On Windows (_WIN32), this simply includes <windows.h> with zero overhead.
#pragma once

#ifdef _WIN32
#include <windows.h>
#else

#include <atomic>
#include <cerrno>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <filesystem>
#include <memory>
#include <mutex>
#include <new>
#include <shared_mutex>
#include <string>
#include <strings.h>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <dirent.h>
#include <fcntl.h>
#include <fnmatch.h>
#include <pthread.h>
#include <sched.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/sysinfo.h>
#include <time.h>
#include <unistd.h>

#ifndef __stdcall
#define __stdcall
#endif
#ifndef WINAPI
#define WINAPI
#endif
#define BCRYPT_RNG_ALGORITHM L"RNG"
inline int _wcsicmp(const wchar_t* a, const wchar_t* b) {
    if (!a || !b) return a == b ? 0 : (a ? 1 : -1);
    auto fold = [](wchar_t c) -> wint_t {
        if (c >= L'A' && c <= L'Z') return static_cast<wint_t>(c + 32);
        if ((c >= 0x00C0 && c <= 0x00D6) || (c >= 0x00D8 && c <= 0x00DE)) return static_cast<wint_t>(c + 32);
        return static_cast<wint_t>(c);
    };
    while (*a && *b) {
        const wint_t fa = fold(*a++), fb = fold(*b++);
        if (fa != fb) return fa < fb ? -1 : 1;
    }
    return *a == *b ? 0 : (*a ? 1 : -1);
}
#ifndef CALLBACK
#define CALLBACK
#endif
#ifndef __cdecl
#define __cdecl
#endif
#ifndef NTAPI
#define NTAPI
#endif

using BOOL = int;
using BOOLEAN = unsigned char;
using BYTE = uint8_t;
using UCHAR = unsigned char;
using PUCHAR = unsigned char*;
using LONG = int32_t;
using ULONG = uint32_t;
using DWORD = uint32_t;
using PDWORD = DWORD*;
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
inline constexpr LSTATUS ERROR_ACCESS_DENIED = 5;
inline constexpr LSTATUS ERROR_INVALID_HANDLE = 6;
inline constexpr LSTATUS ERROR_SHARING_VIOLATION = 32;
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

using FARPROC = intptr_t(WINAPI*)();
inline HMODULE LoadLibraryExW(LPCWSTR, void*, DWORD) noexcept { return nullptr; }
inline FARPROC GetProcAddress(HMODULE, LPCSTR) noexcept { return nullptr; }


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

// ---- COM / GUID / IUnknown basics -------------------------------------------------------------------------------

#ifndef STDMETHODCALLTYPE
#define STDMETHODCALLTYPE __stdcall
#endif

using SHORT = int16_t;
using USHORT = uint16_t;
using LONGLONG = int64_t;
using ULONGLONG = uint64_t;
using DWORD64 = uint64_t;
using SIZE_T = size_t;
using HANDLE = void*;
using LPSECURITY_ATTRIBUTES = void*;

#define INVALID_HANDLE_VALUE (reinterpret_cast<HANDLE>(static_cast<intptr_t>(-1)))

inline constexpr HRESULT S_FALSE = 1;
inline constexpr HRESULT E_NOINTERFACE = static_cast<HRESULT>(0x80004002u);
inline constexpr HRESULT E_ABORT = static_cast<HRESULT>(0x80004004u);
inline constexpr HRESULT E_HANDLE = static_cast<HRESULT>(0x80070006u);
inline constexpr HRESULT E_ACCESSDENIED = static_cast<HRESULT>(0x80070005u);
inline constexpr HRESULT E_UNEXPECTED = static_cast<HRESULT>(0x8000FFFFu);

struct GUID {
    uint32_t Data1;
    uint16_t Data2;
    uint16_t Data3;
    uint8_t Data4[8];
};
using IID = GUID;
using CLSID = GUID;
using REFGUID = const GUID&;
using REFIID = const IID&;
using REFCLSID = const CLSID&;

inline bool operator==(REFGUID a, REFGUID b) noexcept { return std::memcmp(&a, &b, sizeof(GUID)) == 0; }
inline bool operator!=(REFGUID a, REFGUID b) noexcept { return !(a == b); }
inline BOOL IsEqualGUID(REFGUID a, REFGUID b) noexcept { return a == b ? TRUE : FALSE; }
inline BOOL IsEqualIID(REFIID a, REFIID b) noexcept { return a == b ? TRUE : FALSE; }
inline BOOL IsEqualCLSID(REFCLSID a, REFCLSID b) noexcept { return a == b ? TRUE : FALSE; }

inline constexpr IID IID_IUnknown = {0x00000000, 0x0000, 0x0000, {0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};

struct IUnknown {
    virtual HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppvObject) = 0;
    virtual ULONG STDMETHODCALLTYPE AddRef() = 0;
    virtual ULONG STDMETHODCALLTYPE Release() = 0;
};
using LPUNKNOWN = IUnknown*;

// ---- Process / Thread / Environment / Timing --------------------------------------------------------------------

union LARGE_INTEGER {
    struct {
        DWORD LowPart;
        LONG HighPart;
    };
    struct {
        DWORD LowPart;
        LONG HighPart;
    } u;
    LONGLONG QuadPart;
};

inline BOOL QueryPerformanceFrequency(LARGE_INTEGER* freq) noexcept {
    if (!freq) return FALSE;
    freq->QuadPart = 1000000000LL;  // nanoseconds
    return TRUE;
}

inline BOOL QueryPerformanceCounter(LARGE_INTEGER* count) noexcept {
    if (!count) return FALSE;
    struct timespec ts {};
    ::clock_gettime(CLOCK_MONOTONIC, &ts);
    count->QuadPart = static_cast<LONGLONG>(ts.tv_sec) * 1000000000LL + static_cast<LONGLONG>(ts.tv_nsec);
    return TRUE;
}

inline DWORD GetCurrentProcessId() noexcept { return static_cast<DWORD>(::getpid()); }

inline DWORD GetCurrentThreadId() noexcept {
    return static_cast<DWORD>(::syscall(SYS_gettid));
}

inline HANDLE GetCurrentProcess() noexcept {
    return reinterpret_cast<HANDLE>(static_cast<intptr_t>(-1));
}

inline void Sleep(DWORD ms) noexcept {
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

inline BOOL SetEnvironmentVariableA(LPCSTR name, LPCSTR value) noexcept {
    if (!name || !*name) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    const int rc = value ? ::setenv(name, value, 1) : ::unsetenv(name);
    if (rc != 0) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    return TRUE;
}

// ---- VirtualAlloc / VirtualFree (mmap / munmap) -----------------------------------------------------------------

inline constexpr DWORD MEM_COMMIT = 0x00001000u;
inline constexpr DWORD MEM_RESERVE = 0x00002000u;
inline constexpr DWORD MEM_DECOMMIT = 0x00004000u;
inline constexpr DWORD MEM_RELEASE = 0x00008000u;

inline constexpr DWORD PAGE_NOACCESS = 0x01u;
inline constexpr DWORD PAGE_READONLY = 0x02u;
inline constexpr DWORD PAGE_READWRITE = 0x04u;
inline constexpr DWORD PAGE_EXECUTE_READ = 0x20u;
inline constexpr DWORD PAGE_EXECUTE_READWRITE = 0x40u;

namespace win32_compat_detail {
inline int page_prot_to_mmap(DWORD protect) noexcept {
    if (protect & PAGE_EXECUTE_READWRITE) return PROT_READ | PROT_WRITE | PROT_EXEC;
    if (protect & PAGE_EXECUTE_READ) return PROT_READ | PROT_EXEC;
    if (protect & PAGE_READWRITE) return PROT_READ | PROT_WRITE;
    if (protect & PAGE_READONLY) return PROT_READ;
    return PROT_NONE;
}

struct VmEntry {
    void* ptr;
    size_t size;
};

struct VmTracker {
    std::mutex mu;
    VmEntry* entries = nullptr;
    size_t count = 0;
    size_t capacity = 0;

    bool record(void* ptr, size_t size) noexcept {
        for (size_t i = 0; i < count; ++i) {
            if (entries[i].ptr == ptr) {
                entries[i].size = size;
                return true;
            }
        }
        if (count == capacity) {
            const size_t next_cap = capacity ? capacity * 2 : 64;
            auto* grown = static_cast<VmEntry*>(std::realloc(entries, next_cap * sizeof(VmEntry)));
            if (!grown) return false;
            entries = grown;
            capacity = next_cap;
        }
        entries[count++] = {ptr, size};
        return true;
    }

    bool take(void* ptr, size_t& out_size) noexcept {
        for (size_t i = 0; i < count; ++i) {
            if (entries[i].ptr == ptr) {
                out_size = entries[i].size;
                entries[i] = entries[--count];
                return true;
            }
        }
        return false;
    }
};
inline constinit VmTracker g_vm_tracker{};
inline VmTracker& vm_tracker() noexcept { return g_vm_tracker; }
}  // namespace win32_compat_detail

inline LPVOID VirtualAlloc(LPVOID addr, SIZE_T size, DWORD alloc_type, DWORD protect) noexcept {
    if (size == 0) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return nullptr;
    }
    auto& tr = win32_compat_detail::vm_tracker();
    // Commit inside an already-reserved region at exact base
    if (addr && (alloc_type & MEM_COMMIT) && !(alloc_type & MEM_RESERVE)) {
        const int prot = win32_compat_detail::page_prot_to_mmap(protect);
        if (::mprotect(addr, size, prot) == 0) return addr;
    }
    const int prot = (alloc_type & MEM_COMMIT) ? win32_compat_detail::page_prot_to_mmap(protect) : PROT_NONE;
    void* p = ::mmap(addr, size, prot, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (p == MAP_FAILED) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return nullptr;
    }
    {
        std::lock_guard<std::mutex> lock(tr.mu);
        if (!tr.record(p, size)) {
            ::munmap(p, size);
            SetLastError(ERROR_NOT_ENOUGH_MEMORY);
            return nullptr;
        }
    }
    return p;
}

inline BOOL VirtualFree(LPVOID addr, SIZE_T size, DWORD free_type) noexcept {
    if (!addr) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    auto& tr = win32_compat_detail::vm_tracker();
    if (free_type == MEM_DECOMMIT) {
        if (size == 0) {
            SetLastError(ERROR_INVALID_PARAMETER);
            return FALSE;
        }
        return ::mprotect(addr, size, PROT_NONE) == 0 ? TRUE : FALSE;
    }
    if (free_type != MEM_RELEASE || size != 0) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    size_t mapped_len = 0;
    {
        std::lock_guard<std::mutex> lock(tr.mu);
        if (!tr.take(addr, mapped_len)) {
            SetLastError(ERROR_INVALID_PARAMETER);
            return FALSE;
        }
    }
    return ::munmap(addr, mapped_len) == 0 ? TRUE : FALSE;
}

// ---- Kernel Event HANDLEs (CreateEvent / SetEvent / ResetEvent / WaitForSingleObject / DuplicateHandle) ---------

inline constexpr DWORD INFINITE = 0xFFFFFFFFu;
inline constexpr DWORD WAIT_OBJECT_0 = 0x00000000u;
inline constexpr DWORD WAIT_TIMEOUT = 0x00000102u;
inline constexpr DWORD WAIT_FAILED = 0xFFFFFFFFu;
inline constexpr DWORD DUPLICATE_SAME_ACCESS = 0x00000002u;

namespace win32_compat_detail {
struct PosixEvent {
    std::mutex mu;
    std::condition_variable cv;
    bool manual_reset = false;
    bool signaled = false;

    PosixEvent(bool manual, bool initial) : manual_reset(manual), signaled(initial) {}
};

// Global waitable-event broadcaster so WaitForMultipleObjects wakes immediately with zero busy-wait.
struct WaitBus {
    std::mutex mu;
    std::condition_variable cv;
    uint64_t seq = 0;
};
inline WaitBus& wait_bus() {
    static auto* b = new WaitBus();
    return *b;
}
inline void notify_wait_bus() noexcept {
    auto& b = wait_bus();
    {
        std::lock_guard<std::mutex> lock(b.mu);
        ++b.seq;
    }
    b.cv.notify_all();
}

struct ThreadState {
    std::shared_ptr<PosixEvent> event;
    std::shared_ptr<std::atomic<DWORD>> exit_code;
    std::atomic<bool> finished{false};
    std::mutex pt_mu;
    pthread_t pt{};
    bool has_pt = false;
};

struct HandleSlot {
    std::shared_ptr<PosixEvent> event;
    std::shared_ptr<std::atomic<DWORD>> thread_exit_code;
    int fd = -1;
    uint64_t dev = 0;
    uint64_t ino = 0;
    bool blocks_delete = false;
    std::shared_ptr<ThreadState> thread_state;
    void* find_state = nullptr;
};

inline thread_local std::shared_ptr<ThreadState> t_current_thread_state;

struct HandleTable {
    std::mutex mu;
    std::unordered_set<HandleSlot*> live;
};

inline HandleTable& handle_table() {
    static auto* t = new HandleTable();
    return *t;
}

inline std::shared_ptr<PosixEvent> lookup_event(HANDLE h) {
    if (!h || h == INVALID_HANDLE_VALUE) return nullptr;
    auto& tbl = handle_table();
    std::lock_guard<std::mutex> lock(tbl.mu);
    auto* slot = static_cast<HandleSlot*>(h);
    if (tbl.live.find(slot) == tbl.live.end()) return nullptr;
    return slot->event;
}
}  // namespace win32_compat_detail

inline HANDLE CreateEventW(LPSECURITY_ATTRIBUTES, BOOL manual_reset, BOOL initial_state, LPCWSTR) noexcept {
    auto ev = std::make_shared<win32_compat_detail::PosixEvent>(manual_reset != FALSE, initial_state != FALSE);
    auto* slot = new (std::nothrow) win32_compat_detail::HandleSlot{std::move(ev), nullptr};
    if (!slot) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return nullptr;
    }
    auto& tbl = win32_compat_detail::handle_table();
    std::lock_guard<std::mutex> lock(tbl.mu);
    tbl.live.insert(slot);
    return slot;
}

inline HANDLE CreateEventA(LPSECURITY_ATTRIBUTES sa, BOOL manual_reset, BOOL initial_state, LPCSTR) noexcept {
    return CreateEventW(sa, manual_reset, initial_state, nullptr);
}

inline BOOL SetEvent(HANDLE h) noexcept {
    auto ev = win32_compat_detail::lookup_event(h);
    if (!ev) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    {
        std::lock_guard<std::mutex> lock(ev->mu);
        ev->signaled = true;
    }
    if (ev->manual_reset) {
        ev->cv.notify_all();
    } else {
        ev->cv.notify_one();
    }
    win32_compat_detail::notify_wait_bus();
    return TRUE;
}

inline BOOL ResetEvent(HANDLE h) noexcept {
    auto ev = win32_compat_detail::lookup_event(h);
    if (!ev) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    std::lock_guard<std::mutex> lock(ev->mu);
    ev->signaled = false;
    return TRUE;
}

inline DWORD WaitForSingleObject(HANDLE h, DWORD timeout_ms) noexcept {
    auto ev = win32_compat_detail::lookup_event(h);
    if (!ev) {
        SetLastError(ERROR_INVALID_HANDLE);
        return WAIT_FAILED;
    }
    std::unique_lock<std::mutex> lock(ev->mu);
    if (timeout_ms == INFINITE) {
        ev->cv.wait(lock, [&] { return ev->signaled; });
    } else if (timeout_ms == 0) {
        if (!ev->signaled) return WAIT_TIMEOUT;
    } else {
        if (!ev->cv.wait_for(lock, std::chrono::milliseconds(timeout_ms), [&] { return ev->signaled; })) {
            return WAIT_TIMEOUT;
        }
    }
    if (!ev->manual_reset) ev->signaled = false;
    return WAIT_OBJECT_0;
}

inline BOOL DuplicateHandle(HANDLE, HANDLE src, HANDLE, HANDLE* dst, DWORD, BOOL, DWORD) noexcept {
    if (!dst) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    *dst = nullptr;
    auto ev = win32_compat_detail::lookup_event(src);
    if (!ev) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    auto* slot = new (std::nothrow) win32_compat_detail::HandleSlot{std::move(ev), nullptr};
    if (!slot) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return FALSE;
    }
    auto& tbl = win32_compat_detail::handle_table();
    std::lock_guard<std::mutex> lock(tbl.mu);
    tbl.live.insert(slot);
    *dst = slot;
    return TRUE;
}

inline BOOL CloseHandle(HANDLE h) noexcept {
    if (!h || h == INVALID_HANDLE_VALUE) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    win32_compat_detail::HandleSlot* victim = nullptr;
    {
        auto& tbl = win32_compat_detail::handle_table();
        std::lock_guard<std::mutex> lock(tbl.mu);
        auto* slot = static_cast<win32_compat_detail::HandleSlot*>(h);
        auto it = tbl.live.find(slot);
        if (it == tbl.live.end()) {
            SetLastError(ERROR_INVALID_HANDLE);
            return FALSE;
        }
        victim = *it;
        tbl.live.erase(it);
    }
    if (!victim) return FALSE;
    if (victim->fd >= 0) ::close(victim->fd);
    delete victim;
    return TRUE;
}

inline constexpr DWORD STILL_ACTIVE = 259u;
inline constexpr DWORD STACK_SIZE_PARAM_IS_A_RESERVATION = 0x00010000u;
inline constexpr DWORD MAXIMUM_WAIT_OBJECTS = 64u;
using LPTHREAD_START_ROUTINE = DWORD(WINAPI*)(LPVOID);

inline DWORD WaitForMultipleObjects(DWORD count, const HANDLE* handles, BOOL wait_all, DWORD timeout_ms) noexcept {
    if (count == 0 || count > MAXIMUM_WAIT_OBJECTS || !handles) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return WAIT_FAILED;
    }
    std::shared_ptr<win32_compat_detail::PosixEvent> evs[MAXIMUM_WAIT_OBJECTS];
    for (DWORD i = 0; i < count; ++i) {
        evs[i] = win32_compat_detail::lookup_event(handles[i]);
        if (!evs[i]) {
            SetLastError(ERROR_INVALID_HANDLE);
            return WAIT_FAILED;
        }
    }
    const auto deadline = (timeout_ms == INFINITE)
                              ? std::chrono::steady_clock::time_point::max()
                              : std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout_ms);
    auto& bus = win32_compat_detail::wait_bus();
    for (;;) {
        uint64_t snap = 0;
        {
            std::lock_guard<std::mutex> lock(bus.mu);
            snap = bus.seq;
        }
        if (wait_all) {
            bool all_ok = true;
            for (DWORD i = 0; i < count; ++i) {
                std::lock_guard<std::mutex> elock(evs[i]->mu);
                if (!evs[i]->signaled) {
                    all_ok = false;
                    break;
                }
            }
            if (all_ok) {
                for (DWORD i = 0; i < count; ++i) {
                    std::lock_guard<std::mutex> elock(evs[i]->mu);
                    if (!evs[i]->manual_reset) evs[i]->signaled = false;
                }
                return WAIT_OBJECT_0;
            }
        } else {
            for (DWORD i = 0; i < count; ++i) {
                std::lock_guard<std::mutex> elock(evs[i]->mu);
                if (evs[i]->signaled) {
                    if (!evs[i]->manual_reset) evs[i]->signaled = false;
                    return WAIT_OBJECT_0 + i;
                }
            }
        }
        if (timeout_ms == 0) return WAIT_TIMEOUT;
        std::unique_lock<std::mutex> lock(bus.mu);
        if (bus.seq != snap) continue;
        if (timeout_ms == INFINITE) {
            bus.cv.wait(lock, [&] { return bus.seq != snap; });
        } else {
            const auto now = std::chrono::steady_clock::now();
            if (now >= deadline) return WAIT_TIMEOUT;
            bus.cv.wait_until(lock, deadline, [&] { return bus.seq != snap; });
            if (bus.seq == snap && std::chrono::steady_clock::now() >= deadline) return WAIT_TIMEOUT;
        }
    }
}

namespace win32_compat_detail {
struct PthreadStartPack {
    LPTHREAD_START_ROUTINE start;
    LPVOID param;
    std::shared_ptr<ThreadState> state;
};

inline void finish_thread_state(const std::shared_ptr<ThreadState>& st, DWORD rc) noexcept {
    bool expected = false;
    if (!st->finished.compare_exchange_strong(expected, true, std::memory_order_acq_rel)) return;
    st->exit_code->store(rc, std::memory_order_release);
    {
        std::lock_guard<std::mutex> lock(st->event->mu);
        st->event->signaled = true;
    }
    st->event->cv.notify_all();
    notify_wait_bus();
}

inline void* pthread_trampoline(void* arg) {
    std::unique_ptr<PthreadStartPack> pack(static_cast<PthreadStartPack*>(arg));
    t_current_thread_state = pack->state;
    const DWORD rc = pack->start(pack->param);
    finish_thread_state(pack->state, rc);
    t_current_thread_state.reset();
    return nullptr;
}
}  // namespace win32_compat_detail

inline HANDLE CreateThread(LPSECURITY_ATTRIBUTES, SIZE_T stack_size, LPTHREAD_START_ROUTINE start, LPVOID param, DWORD,
                           LPDWORD out_tid) noexcept {
    if (!start) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return nullptr;
    }
    auto ev = std::make_shared<win32_compat_detail::PosixEvent>(true, false);
    auto code = std::make_shared<std::atomic<DWORD>>(STILL_ACTIVE);
    auto st = std::make_shared<win32_compat_detail::ThreadState>();
    st->event = ev;
    st->exit_code = code;

    auto* slot = new (std::nothrow) win32_compat_detail::HandleSlot{ev, code};
    if (!slot) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return nullptr;
    }
    slot->thread_state = st;

    auto* pack = new (std::nothrow) win32_compat_detail::PthreadStartPack{start, param, st};
    if (!pack) {
        delete slot;
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return nullptr;
    }

    pthread_attr_t attr;
    pthread_attr_init(&attr);
    if (stack_size > 0) {
        const size_t min_stack = 64u * 1024u;
        const size_t want = stack_size < min_stack ? min_stack : stack_size;
        pthread_attr_setstacksize(&attr, want);
    }
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);

    {
        auto& tbl = win32_compat_detail::handle_table();
        std::lock_guard<std::mutex> lock(tbl.mu);
        tbl.live.insert(slot);
    }

    pthread_t pt{};
    int rc = 0;
    {
        std::lock_guard<std::mutex> ptl(st->pt_mu);
        rc = ::pthread_create(&pt, &attr, &win32_compat_detail::pthread_trampoline, pack);
        if (rc == 0) {
            st->pt = pt;
            st->has_pt = true;
        }
    }
    pthread_attr_destroy(&attr);
    if (rc != 0) {
        delete pack;
        CloseHandle(slot);
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return nullptr;
    }
    if (out_tid) *out_tid = 0;
    return slot;
}

// Not noexcept: glibc implements pthread_exit via abi::__forced_unwind, which triggers std::terminate if ExitThread is noexcept.
[[noreturn]] inline void ExitThread(DWORD exit_code) {
    if (auto st = win32_compat_detail::t_current_thread_state) {
        win32_compat_detail::finish_thread_state(st, exit_code);
        win32_compat_detail::t_current_thread_state.reset();
    }
    ::pthread_exit(nullptr);
}

[[noreturn]] inline void ExitProcess(UINT exit_code) noexcept {
    std::_Exit(static_cast<int>(exit_code));
}

inline HANDLE GetCurrentThread() noexcept {
    return reinterpret_cast<HANDLE>(static_cast<intptr_t>(-2));
}

inline BOOL GetExitCodeThread(HANDLE h, LPDWORD out_code) noexcept {
    if (!out_code) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    if (!h || h == INVALID_HANDLE_VALUE) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    std::shared_ptr<std::atomic<DWORD>> code;
    {
        auto& tbl = win32_compat_detail::handle_table();
        std::lock_guard<std::mutex> lock(tbl.mu);
        auto* slot = static_cast<win32_compat_detail::HandleSlot*>(h);
        auto it = tbl.live.find(slot);
        if (it == tbl.live.end() || !(*it)->thread_exit_code) {
            SetLastError(ERROR_INVALID_HANDLE);
            return FALSE;
        }
        code = (*it)->thread_exit_code;
    }
    *out_code = code->load(std::memory_order_acquire);
    return TRUE;
}

// ---- SAL / STDAPI / CRT _s / Wide Env / FileTime / Module Loader helpers (Block 4) ------------------------------

#ifndef _In_
#define _In_
#endif
#ifndef _In_opt_
#define _In_opt_
#endif
#ifndef _Inout_
#define _Inout_
#endif
#ifndef _Inout_opt_
#define _Inout_opt_
#endif
#ifndef _Out_
#define _Out_
#endif
#ifndef _Out_opt_
#define _Out_opt_
#endif
#ifndef _Out_writes_bytes_to_opt_
#define _Out_writes_bytes_to_opt_(a, b)
#endif
#ifndef UNREFERENCED_PARAMETER
#define UNREFERENCED_PARAMETER(x) ((void)(x))
#endif
#ifndef ARRAYSIZE
#define ARRAYSIZE(a) (sizeof(a) / sizeof((a)[0]))
#endif
#ifndef _HRESULT_TYPEDEF_
#define _HRESULT_TYPEDEF_(x) (static_cast<HRESULT>(x))
#endif
#ifndef STDAPI
#define STDAPI extern "C" HRESULT __stdcall
#endif
#ifndef STDAPI_
#define STDAPI_(type) extern "C" type __stdcall
#endif

using VOID = void;
using errno_t = int;

inline constexpr DWORD MAX_PATH = 260;
inline constexpr UINT CP_ACP = 0;
inline constexpr HRESULT E_PENDING = static_cast<HRESULT>(0x8000000Au);

inline constexpr LSTATUS ERROR_PATH_NOT_FOUND = 3;
inline constexpr LSTATUS ERROR_NOT_SUPPORTED = 50;
inline constexpr LSTATUS ERROR_DISK_FULL = 112;
inline constexpr LSTATUS ERROR_ALREADY_EXISTS = 183;
inline constexpr LSTATUS ERROR_NO_TASK_QUEUE = 427;
inline constexpr LSTATUS ERROR_NETWORK_UNREACHABLE = 1231;

#ifndef E_NOT_SUFFICIENT_BUFFER
#define E_NOT_SUFFICIENT_BUFFER HRESULT_FROM_WIN32(ERROR_INSUFFICIENT_BUFFER)
#endif

inline constexpr DWORD LOAD_LIBRARY_AS_DATAFILE = 0x00000002u;
inline constexpr DWORD LOAD_LIBRARY_AS_IMAGE_RESOURCE = 0x00000020u;
inline constexpr DWORD LOAD_LIBRARY_AS_DATAFILE_EXCLUSIVE = 0x00000040u;

#ifndef IS_INTRESOURCE
#define IS_INTRESOURCE(r) ((reinterpret_cast<uintptr_t>(r) >> 16) == 0)
#endif

inline int _stricmp(const char* a, const char* b) { return ::strcasecmp(a, b); }
inline int _strnicmp(const char* a, const char* b, size_t n) { return ::strncasecmp(a, b, n); }
inline int _wcsnicmp(const wchar_t* a, const wchar_t* b, size_t n) { return ::wcsncasecmp(a, b, n); }
inline int _dup(int fd) noexcept { return ::dup(fd); }
inline int _dup2(int fd1, int fd2) noexcept { return ::dup2(fd1, fd2); }
inline int _fileno(FILE* f) noexcept { return ::fileno(f); }
inline int _close(int fd) noexcept { return ::close(fd); }

inline UINT GetTempFileNameA(LPCSTR path_name, LPCSTR prefix, UINT unique, LPSTR out_name) noexcept {
    if (!path_name || !out_name) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return 0;
    }
    std::string base(path_name);
    for (char& c : base) if (c == '\\') c = '/';
    if (!base.empty() && base.back() != '/') base.push_back('/');
    char pre[4] = {'t', 'm', 'p', '\0'};
    if (prefix) {
        for (size_t i = 0; i < 3 && prefix[i]; ++i) pre[i] = prefix[i];
    }
    static std::atomic<uint32_t> s_seq{1};
    for (uint32_t attempt = 0; attempt < 65535u; ++attempt) {
        const uint16_t num = unique ? static_cast<uint16_t>(unique)
                                    : static_cast<uint16_t>((s_seq.fetch_add(1, std::memory_order_relaxed) & 0xFFFFu) | 1u);
        char leaf[32];
        std::snprintf(leaf, sizeof(leaf), "%s%04X.tmp", pre, static_cast<unsigned>(num));
        const std::string full = base + leaf;
        if (full.size() >= MAX_PATH) {
            SetLastError(ERROR_INSUFFICIENT_BUFFER);
            return 0;
        }
        if (unique) {
            std::memcpy(out_name, full.c_str(), full.size() + 1);
            return num;
        }
        const int fd = ::open(full.c_str(), O_CREAT | O_EXCL | O_RDWR, 0600);
        if (fd >= 0) {
            ::close(fd);
            std::memcpy(out_name, full.c_str(), full.size() + 1);
            return num;
        }
        if (errno != EEXIST) break;
    }
    SetLastError(ERROR_PATH_NOT_FOUND);
    return 0;
}

inline LONG InterlockedIncrement(volatile LONG* v) noexcept {
    return __atomic_add_fetch(v, 1, __ATOMIC_SEQ_CST);
}
inline LONG InterlockedDecrement(volatile LONG* v) noexcept {
    return __atomic_sub_fetch(v, 1, __ATOMIC_SEQ_CST);
}
inline LONG InterlockedExchange(volatile LONG* v, LONG x) noexcept {
    return __atomic_exchange_n(v, x, __ATOMIC_SEQ_CST);
}
inline LONG InterlockedCompareExchange(volatile LONG* dst, LONG exch, LONG comp) noexcept {
    __atomic_compare_exchange_n(dst, &comp, exch, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    return comp;
}

inline constexpr size_t _TRUNCATE = static_cast<size_t>(-1);

inline errno_t strcpy_s(char* dst, size_t dst_sz, const char* src) noexcept {
    if (!dst || dst_sz == 0) return EINVAL;
    if (!src) {
        dst[0] = '\0';
        return EINVAL;
    }
    const size_t n = std::strlen(src);
    if (n >= dst_sz) {
        dst[0] = '\0';
        return ERANGE;
    }
    std::memcpy(dst, src, n + 1);
    return 0;
}
template <size_t N>
inline errno_t strcpy_s(char (&dst)[N], const char* src) noexcept {
    return strcpy_s(dst, N, src);
}

inline errno_t strncpy_s(char* dst, size_t dst_sz, const char* src, size_t count) noexcept {
    if (!dst || dst_sz == 0) return EINVAL;
    if (!src) {
        dst[0] = '\0';
        return EINVAL;
    }
    const size_t src_len = std::strlen(src);
    if (count == _TRUNCATE) {
        const size_t copy_n = src_len < (dst_sz - 1) ? src_len : (dst_sz - 1);
        std::memcpy(dst, src, copy_n);
        dst[copy_n] = '\0';
        return src_len >= dst_sz ? 80 /* STRUNCATE */ : 0;
    }
    const size_t copy_n = src_len < count ? src_len : count;
    if (copy_n >= dst_sz) {
        dst[0] = '\0';
        return ERANGE;
    }
    std::memcpy(dst, src, copy_n);
    dst[copy_n] = '\0';
    return 0;
}
template <size_t N>
inline errno_t strncpy_s(char (&dst)[N], const char* src, size_t count) noexcept {
    return strncpy_s(dst, N, src, count);
}

inline errno_t fopen_s(FILE** out, const char* path, const char* mode) noexcept {
    if (!out) return EINVAL;
    *out = nullptr;
    if (!path || !mode) return EINVAL;
    errno = 0;
    *out = std::fopen(path, mode);
    return *out ? 0 : (errno ? errno : EIO);
}

inline errno_t getenv_s(size_t* out_len, char* buf, size_t buf_sz, const char* name) noexcept {
    if (!out_len || !name) return EINVAL;
    if ((!buf && buf_sz > 0) || (buf && buf_sz == 0)) return EINVAL;
    const char* val = std::getenv(name);
    if (!val) {
        *out_len = 0;
        if (buf && buf_sz > 0) buf[0] = '\0';
        return 0;
    }
    const size_t needed = std::strlen(val) + 1;
    *out_len = needed;
    if (!buf) return 0;
    if (buf_sz < needed) {
        buf[0] = '\0';
        return ERANGE;
    }
    std::memcpy(buf, val, needed);
    return 0;
}
template <size_t N>
inline errno_t getenv_s(size_t* out_len, char (&buf)[N], const char* name) noexcept {
    return getenv_s(out_len, buf, N, name);
}

inline int MultiByteToWideChar(UINT, DWORD, LPCSTR src, int src_len, LPWSTR dst, int dst_len) {
    if (!src) return 0;
    const size_t n = (src_len < 0) ? (std::strlen(src) + 1) : static_cast<size_t>(src_len);
    std::wstring out;
    out.reserve(n);
    size_t i = 0;
    while (i < n) {
        const unsigned char b0 = static_cast<unsigned char>(src[i]);
        if (b0 < 0x80u) {
            out.push_back(static_cast<wchar_t>(b0));
            ++i;
        } else if ((b0 & 0xE0u) == 0xC0u && i + 1 < n && (static_cast<unsigned char>(src[i + 1]) & 0xC0u) == 0x80u) {
            const uint32_t cp = ((b0 & 0x1Fu) << 6) | (static_cast<unsigned char>(src[i + 1]) & 0x3Fu);
            out.push_back(static_cast<wchar_t>(cp));
            i += 2;
        } else if ((b0 & 0xF0u) == 0xE0u && i + 2 < n && (static_cast<unsigned char>(src[i + 1]) & 0xC0u) == 0x80u &&
                   (static_cast<unsigned char>(src[i + 2]) & 0xC0u) == 0x80u) {
            const uint32_t cp = ((b0 & 0x0Fu) << 12) | ((static_cast<unsigned char>(src[i + 1]) & 0x3Fu) << 6) |
                                (static_cast<unsigned char>(src[i + 2]) & 0x3Fu);
            out.push_back(static_cast<wchar_t>(cp));
            i += 3;
        } else if ((b0 & 0xF8u) == 0xF0u && i + 3 < n && (static_cast<unsigned char>(src[i + 1]) & 0xC0u) == 0x80u &&
                   (static_cast<unsigned char>(src[i + 2]) & 0xC0u) == 0x80u &&
                   (static_cast<unsigned char>(src[i + 3]) & 0xC0u) == 0x80u) {
            const uint32_t cp = ((b0 & 0x07u) << 18) | ((static_cast<unsigned char>(src[i + 1]) & 0x3Fu) << 12) |
                                ((static_cast<unsigned char>(src[i + 2]) & 0x3Fu) << 6) |
                                (static_cast<unsigned char>(src[i + 3]) & 0x3Fu);
            out.push_back(static_cast<wchar_t>(cp));
            i += 4;
        } else {
            out.push_back(static_cast<wchar_t>(b0));
            ++i;
        }
    }
    if (!dst || dst_len == 0) return static_cast<int>(out.size());
    if (static_cast<size_t>(dst_len) < out.size()) {
        SetLastError(ERROR_INSUFFICIENT_BUFFER);
        return 0;
    }
    std::memcpy(dst, out.data(), out.size() * sizeof(wchar_t));
    return static_cast<int>(out.size());
}

namespace win32_compat_detail {
inline std::string wide_to_utf8_str(LPCWSTR w) {
    if (!w) return {};
    const int bytes = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
    if (bytes <= 1) return {};
    std::string s(static_cast<size_t>(bytes - 1), '\0');
    std::string tmp(static_cast<size_t>(bytes), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w, -1, tmp.data(), bytes, nullptr, nullptr);
    s.assign(tmp.c_str());
    return s;
}
}  // namespace win32_compat_detail

inline DWORD GetEnvironmentVariableW(LPCWSTR name, LPWSTR buffer, DWORD size) {
    if (!name) return 0;
    const std::string key = win32_compat_detail::wide_to_utf8_str(name);
    const char* val = std::getenv(key.c_str());
    if (!val) {
        SetLastError(203 /* ERROR_ENVVAR_NOT_FOUND */);
        return 0;
    }
    const int wlen_with_nul = MultiByteToWideChar(CP_UTF8, 0, val, -1, nullptr, 0);
    if (wlen_with_nul <= 0) return 0;
    const DWORD chars = static_cast<DWORD>(wlen_with_nul - 1);
    if (!buffer || size <= chars) return static_cast<DWORD>(wlen_with_nul);
    MultiByteToWideChar(CP_UTF8, 0, val, -1, buffer, static_cast<int>(size));
    return chars;
}

inline BOOL SetEnvironmentVariableW(LPCWSTR name, LPCWSTR value) noexcept {
    if (!name || !*name) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    const std::string key = win32_compat_detail::wide_to_utf8_str(name);
    if (!value) return SetEnvironmentVariableA(key.c_str(), nullptr);
    const std::string val = win32_compat_detail::wide_to_utf8_str(value);
    return SetEnvironmentVariableA(key.c_str(), val.c_str());
}

inline BOOL SetEnvironmentVariableW(LPCWSTR name, LPCSTR value) noexcept {
    if (!name || !*name) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    const std::string key = win32_compat_detail::wide_to_utf8_str(name);
    return SetEnvironmentVariableA(key.c_str(), value);
}

inline BOOL SetEnvironmentVariableW(LPCWSTR name, std::nullptr_t) noexcept {
    return SetEnvironmentVariableW(name, static_cast<LPCWSTR>(nullptr));
}

inline errno_t wcscpy_s(wchar_t* dst, size_t dst_sz, const wchar_t* src) noexcept {
    if (!dst || dst_sz == 0) return EINVAL;
    if (!src) {
        dst[0] = L'\0';
        return EINVAL;
    }
    const size_t n = std::wcslen(src);
    if (n >= dst_sz) {
        dst[0] = L'\0';
        return ERANGE;
    }
    std::memcpy(dst, src, (n + 1) * sizeof(wchar_t));
    return 0;
}
template <size_t N>
inline errno_t wcscpy_s(wchar_t (&dst)[N], const wchar_t* src) noexcept {
    return wcscpy_s(dst, N, src);
}

struct MEMORYSTATUSEX {
    DWORD dwLength;
    DWORD dwMemoryLoad;
    ULONGLONG ullTotalPhys;
    ULONGLONG ullAvailPhys;
    ULONGLONG ullTotalPageFile;
    ULONGLONG ullAvailPageFile;
    ULONGLONG ullTotalVirtual;
    ULONGLONG ullAvailVirtual;
    ULONGLONG ullAvailExtendedVirtual;
};

inline BOOL GlobalMemoryStatusEx(MEMORYSTATUSEX* ms) noexcept {
    if (!ms || ms->dwLength != sizeof(MEMORYSTATUSEX)) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    struct sysinfo si {};
    if (::sysinfo(&si) != 0) return FALSE;
    const ULONGLONG unit = si.mem_unit ? static_cast<ULONGLONG>(si.mem_unit) : 1ULL;
    ms->ullTotalPhys = static_cast<ULONGLONG>(si.totalram) * unit;
    ms->ullAvailPhys = static_cast<ULONGLONG>(si.freeram) * unit;
    ms->ullTotalPageFile = ms->ullTotalPhys + static_cast<ULONGLONG>(si.totalswap) * unit;
    ms->ullAvailPageFile = ms->ullAvailPhys + static_cast<ULONGLONG>(si.freeswap) * unit;
    ms->ullTotalVirtual = 0x00007FFFFFFFFFFFULL;
    ms->ullAvailVirtual = 0x00007FFFFFFFFFFFULL;
    ms->ullAvailExtendedVirtual = 0;
    ms->dwMemoryLoad = ms->ullTotalPhys ? static_cast<DWORD>(100ULL - (ms->ullAvailPhys * 100ULL / ms->ullTotalPhys)) : 0;
    return TRUE;
}

inline constexpr int LOCALE_NAME_MAX_LENGTH = 85;

inline int GetUserDefaultLocaleName(LPWSTR out_name, int cch_name) noexcept {
    if (!out_name || cch_name <= 0) return 0;
    const char* raw = std::getenv("LC_ALL");
    if (!raw || !*raw) raw = std::getenv("LANG");
    std::string tag = "en-US";
    if (raw && *raw && std::strcmp(raw, "C") != 0 && std::strncmp(raw, "C.", 2) != 0 && std::strcmp(raw, "POSIX") != 0) {
        std::string s(raw);
        if (const auto dot = s.find('.'); dot != std::string::npos) s.erase(dot);
        if (const auto at = s.find('@'); at != std::string::npos) s.erase(at);
        for (char& c : s) {
            if (c == '_') c = '-';
        }
        if (!s.empty()) tag = std::move(s);
    }
    return MultiByteToWideChar(CP_UTF8, 0, tag.c_str(), -1, out_name, cch_name);
}

inline BOOL CreateDirectoryA(LPCSTR path, LPSECURITY_ATTRIBUTES) noexcept {
    if (!path) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    std::string norm(path);
    for (char& c : norm) {
        if (c == '\\') c = '/';
    }
    if (::mkdir(norm.c_str(), 0775) == 0) return TRUE;
    SetLastError(errno == EEXIST ? ERROR_ALREADY_EXISTS : ERROR_PATH_NOT_FOUND);
    return FALSE;
}

inline BOOL CreateDirectoryW(LPCWSTR path, LPSECURITY_ATTRIBUTES sa) noexcept {
    if (!path) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    return CreateDirectoryA(win32_compat_detail::wide_to_utf8_str(path).c_str(), sa);
}

namespace win32_compat_detail {
inline DWORD missing_path_error(const std::string& norm) noexcept {
    const auto slash = norm.find_last_of('/');
    if (slash == std::string::npos || slash == 0) return ERROR_FILE_NOT_FOUND;
    const std::string parent = norm.substr(0, slash);
    struct stat pst {};
    if (::stat(parent.c_str(), &pst) != 0) return ERROR_PATH_NOT_FOUND;
    if (!S_ISDIR(pst.st_mode)) return ERROR_PATH_NOT_FOUND;
    return ERROR_FILE_NOT_FOUND;
}
}  // namespace win32_compat_detail

inline BOOL RemoveDirectoryA(LPCSTR path) noexcept {
    if (!path) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    std::string norm(path);
    for (char& c : norm) {
        if (c == '\\') c = '/';
    }
    if (::rmdir(norm.c_str()) == 0) return TRUE;
    SetLastError(errno == ENOENT ? win32_compat_detail::missing_path_error(norm) : ERROR_PATH_NOT_FOUND);
    return FALSE;
}

inline BOOL RemoveDirectoryW(LPCWSTR path) noexcept {
    if (!path) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    return RemoveDirectoryA(win32_compat_detail::wide_to_utf8_str(path).c_str());
}

inline BOOL DeleteFileA(LPCSTR path) noexcept {
    if (!path) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    std::string norm(path);
    for (char& c : norm) {
        if (c == '\\') c = '/';
    }
    struct stat st {};
    if (::stat(norm.c_str(), &st) == 0) {
        if (S_ISDIR(st.st_mode) || (st.st_mode & 0222) == 0) {
            SetLastError(ERROR_ACCESS_DENIED);
            return FALSE;
        }
        auto& tbl = win32_compat_detail::handle_table();
        std::lock_guard<std::mutex> lock(tbl.mu);
        for (auto* s : tbl.live) {
            if (s->fd >= 0 && s->blocks_delete && s->dev == static_cast<uint64_t>(st.st_dev) &&
                s->ino == static_cast<uint64_t>(st.st_ino)) {
                SetLastError(ERROR_SHARING_VIOLATION);
                return FALSE;
            }
        }
    }
    if (::unlink(norm.c_str()) == 0) return TRUE;
    SetLastError(errno == ENOENT ? win32_compat_detail::missing_path_error(norm)
                                 : (errno == ENOTDIR ? ERROR_PATH_NOT_FOUND : ERROR_ACCESS_DENIED));
    return FALSE;
}

inline BOOL DeleteFileW(LPCWSTR path) noexcept {
    if (!path) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    return DeleteFileA(win32_compat_detail::wide_to_utf8_str(path).c_str());
}

inline BOOL CopyFileA(LPCSTR from, LPCSTR to, BOOL fail_if_exists) noexcept {
    if (!from || !to) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    std::string s_from(from), s_to(to);
    for (char& c : s_from) if (c == '\\') c = '/';
    for (char& c : s_to) if (c == '\\') c = '/';
    std::error_code ec;
    const auto opts = fail_if_exists ? std::filesystem::copy_options::none
                                     : std::filesystem::copy_options::overwrite_existing;
    if (std::filesystem::copy_file(s_from, s_to, opts, ec) && !ec) return TRUE;
    SetLastError(ec == std::errc::file_exists ? ERROR_ALREADY_EXISTS : ERROR_FILE_NOT_FOUND);
    return FALSE;
}

inline BOOL CopyFileW(LPCWSTR from, LPCWSTR to, BOOL fail_if_exists) noexcept {
    if (!from || !to) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    return CopyFileA(win32_compat_detail::wide_to_utf8_str(from).c_str(),
                     win32_compat_detail::wide_to_utf8_str(to).c_str(), fail_if_exists);
}

inline BOOL CopyFileW(LPCSTR from, LPCSTR to, BOOL fail_if_exists) noexcept {
    return CopyFileA(from, to, fail_if_exists);
}

inline constexpr DWORD MOVEFILE_REPLACE_EXISTING = 0x00000001u;
inline constexpr DWORD MOVEFILE_COPY_ALLOWED = 0x00000002u;
inline constexpr DWORD MOVEFILE_DELAY_UNTIL_REBOOT = 0x00000004u;
inline constexpr DWORD MOVEFILE_WRITE_THROUGH = 0x00000008u;

inline BOOL MoveFileExA(LPCSTR from, LPCSTR to, DWORD flags) noexcept {
    if (!from || !to) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    std::string s_from(from), s_to(to);
    for (char& c : s_from) if (c == '\\') c = '/';
    for (char& c : s_to) if (c == '\\') c = '/';
    {
        auto& tbl = win32_compat_detail::handle_table();
        std::lock_guard<std::mutex> lock(tbl.mu);
        struct stat st_from {}, st_to {};
        const bool has_from = (::stat(s_from.c_str(), &st_from) == 0);
        const bool has_to = (::stat(s_to.c_str(), &st_to) == 0);
        for (auto* s : tbl.live) {
            if (s->fd < 0 || !s->blocks_delete) continue;
            if ((has_from && s->dev == static_cast<uint64_t>(st_from.st_dev) &&
                 s->ino == static_cast<uint64_t>(st_from.st_ino)) ||
                (has_to && s->dev == static_cast<uint64_t>(st_to.st_dev) &&
                 s->ino == static_cast<uint64_t>(st_to.st_ino))) {
                SetLastError(ERROR_SHARING_VIOLATION);
                return FALSE;
            }
        }
    }
    if (!(flags & MOVEFILE_REPLACE_EXISTING)) {
        struct stat st {};
        if (::stat(s_to.c_str(), &st) == 0) {
            SetLastError(ERROR_ALREADY_EXISTS);
            return FALSE;
        }
    }
    if (::rename(s_from.c_str(), s_to.c_str()) == 0) return TRUE;
    if (errno == EXDEV && (flags & MOVEFILE_COPY_ALLOWED)) {
        if (CopyFileA(s_from.c_str(), s_to.c_str(), (flags & MOVEFILE_REPLACE_EXISTING) ? FALSE : TRUE)) {
            ::unlink(s_from.c_str());
            return TRUE;
        }
    }
    SetLastError(errno == ENOENT ? win32_compat_detail::missing_path_error(s_from)
                                 : (errno == ENOTDIR ? ERROR_PATH_NOT_FOUND : ERROR_ACCESS_DENIED));
    return FALSE;
}

inline BOOL MoveFileExW(LPCWSTR from, LPCWSTR to, DWORD flags) noexcept {
    if (!from || !to) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    return MoveFileExA(win32_compat_detail::wide_to_utf8_str(from).c_str(),
                       win32_compat_detail::wide_to_utf8_str(to).c_str(), flags);
}

inline BOOL MoveFileExW(LPCSTR from, LPCSTR to, DWORD flags) noexcept {
    return MoveFileExA(from, to, flags);
}

inline constexpr ULONG POWER_REQUEST_CONTEXT_VERSION = 0;
inline constexpr DWORD POWER_REQUEST_CONTEXT_SIMPLE_STRING = 0x00000001u;

struct REASON_CONTEXT {
    ULONG Version;
    DWORD Flags;
    union {
        LPWSTR SimpleReasonString;
    } Reason;
};

enum POWER_REQUEST_TYPE {
    PowerRequestDisplayRequired = 0,
    PowerRequestSystemRequired = 1,
    PowerRequestAwayModeRequired = 2,
    PowerRequestExecutionRequired = 3,
};

inline HANDLE PowerCreateRequest(REASON_CONTEXT* ctx) noexcept {
    if (!ctx) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return INVALID_HANDLE_VALUE;
    }
    HANDLE h = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    return h ? h : INVALID_HANDLE_VALUE;
}

inline BOOL PowerSetRequest(HANDLE h, POWER_REQUEST_TYPE) noexcept {
    if (!win32_compat_detail::lookup_event(h)) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    return TRUE;
}

inline BOOL PowerClearRequest(HANDLE h, POWER_REQUEST_TYPE) noexcept {
    if (!win32_compat_detail::lookup_event(h)) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    return TRUE;
}

// ---- Basic CreateFile / ReadFile / WriteFile (with in-process FILE_SHARE_DELETE enforcement) --------------------

inline constexpr DWORD GENERIC_READ = 0x80000000u;
inline constexpr DWORD GENERIC_WRITE = 0x40000000u;
inline constexpr DWORD FILE_SHARE_READ = 0x00000001u;
inline constexpr DWORD FILE_SHARE_WRITE = 0x00000002u;
inline constexpr DWORD FILE_SHARE_DELETE = 0x00000004u;

inline constexpr DWORD CREATE_NEW = 1;
inline constexpr DWORD CREATE_ALWAYS = 2;
inline constexpr DWORD OPEN_EXISTING = 3;
inline constexpr DWORD OPEN_ALWAYS = 4;
inline constexpr DWORD TRUNCATE_EXISTING = 5;

struct OVERLAPPED {
    uintptr_t Internal;
    uintptr_t InternalHigh;
    union {
        struct {
            DWORD Offset;
            DWORD OffsetHigh;
        };
        PVOID Pointer;
    };
    HANDLE hEvent;
};
using LPOVERLAPPED = OVERLAPPED*;

inline HANDLE CreateFileA(LPCSTR path, DWORD access, DWORD share_mode, LPSECURITY_ATTRIBUTES, DWORD disposition, DWORD,
                          HANDLE) noexcept {
    if (!path) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return INVALID_HANDLE_VALUE;
    }
    std::string norm(path);
    for (char& c : norm) if (c == '\\') c = '/';

    int flags = 0;
    const bool r = (access & (GENERIC_READ | 0x10000000u /*GENERIC_ALL*/ | 0x02000000u /*MAXIMUM_ALLOWED*/)) != 0;
    const bool w = (access & (GENERIC_WRITE | 0x10000000u /*GENERIC_ALL*/ | 0x02000000u /*MAXIMUM_ALLOWED*/ |
                              0x0002u /*FILE_WRITE_DATA*/ | 0x0004u /*FILE_APPEND_DATA*/)) != 0;
    if (r && w) flags = O_RDWR;
    else if (w) flags = O_WRONLY;
    else flags = O_RDONLY;

    switch (disposition) {
        case CREATE_NEW: flags |= O_CREAT | O_EXCL; break;
        case CREATE_ALWAYS: flags |= O_CREAT | O_TRUNC; break;
        case OPEN_EXISTING: break;
        case OPEN_ALWAYS: flags |= O_CREAT; break;
        case TRUNCATE_EXISTING: flags |= O_TRUNC; break;
        default:
            SetLastError(ERROR_INVALID_PARAMETER);
            return INVALID_HANDLE_VALUE;
    }

    errno = 0;
    const int fd = ::open(norm.c_str(), flags, 0664);
    if (fd < 0) {
        SetLastError(errno == EEXIST ? ERROR_ALREADY_EXISTS
                                     : (errno == ENOENT ? ERROR_FILE_NOT_FOUND : ERROR_ACCESS_DENIED));
        return INVALID_HANDLE_VALUE;
    }

    struct stat st {};
    ::fstat(fd, &st);
    auto* slot = new (std::nothrow) win32_compat_detail::HandleSlot{
        nullptr, nullptr, fd, static_cast<uint64_t>(st.st_dev), static_cast<uint64_t>(st.st_ino),
        (share_mode & FILE_SHARE_DELETE) == 0};
    if (!slot) {
        ::close(fd);
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return INVALID_HANDLE_VALUE;
    }
    auto& tbl = win32_compat_detail::handle_table();
    std::lock_guard<std::mutex> lock(tbl.mu);
    tbl.live.insert(slot);
    return slot;
}

inline HANDLE CreateFileW(LPCWSTR path, DWORD access, DWORD share_mode, LPSECURITY_ATTRIBUTES sa, DWORD disposition,
                          DWORD flags_attrs, HANDLE tmpl) noexcept {
    if (!path) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return INVALID_HANDLE_VALUE;
    }
    return CreateFileA(win32_compat_detail::wide_to_utf8_str(path).c_str(), access, share_mode, sa, disposition,
                       flags_attrs, tmpl);
}

inline HANDLE CreateFileW(LPCSTR path, DWORD access, DWORD share_mode, LPSECURITY_ATTRIBUTES sa, DWORD disposition,
                          DWORD flags_attrs, HANDLE tmpl) noexcept {
    return CreateFileA(path, access, share_mode, sa, disposition, flags_attrs, tmpl);
}

inline BOOL ReadFile(HANDLE h, LPVOID buf, DWORD to_read, LPDWORD out_read, LPOVERLAPPED ov) noexcept {
    if (out_read) *out_read = 0;
    if (!h || h == INVALID_HANDLE_VALUE || (!buf && to_read > 0)) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    int fd = -1;
    {
        auto& tbl = win32_compat_detail::handle_table();
        std::lock_guard<std::mutex> lock(tbl.mu);
        auto* slot = static_cast<win32_compat_detail::HandleSlot*>(h);
        if (tbl.live.find(slot) == tbl.live.end() || slot->fd < 0) {
            SetLastError(ERROR_INVALID_HANDLE);
            return FALSE;
        }
        fd = slot->fd;
    }
    ssize_t n = -1;
    if (ov) {
        const off_t off = static_cast<off_t>((static_cast<uint64_t>(ov->OffsetHigh) << 32) | ov->Offset);
        n = ::pread(fd, buf, to_read, off);
        if (n >= 0) {
            ov->Internal = 0;
            ov->InternalHigh = static_cast<uintptr_t>(n);
        }
    } else {
        n = ::read(fd, buf, to_read);
    }
    if (n < 0) {
        SetLastError(errno == EFAULT ? 998u /*ERROR_NOACCESS*/ : ERROR_ACCESS_DENIED);
        return FALSE;
    }
    if (out_read) *out_read = static_cast<DWORD>(n);
    return TRUE;
}

inline BOOL WriteFile(HANDLE h, LPCVOID buf, DWORD to_write, LPDWORD out_written, LPOVERLAPPED) noexcept {
    if (out_written) *out_written = 0;
    if (!h || h == INVALID_HANDLE_VALUE || (!buf && to_write > 0)) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    int fd = -1;
    {
        auto& tbl = win32_compat_detail::handle_table();
        std::lock_guard<std::mutex> lock(tbl.mu);
        auto* slot = static_cast<win32_compat_detail::HandleSlot*>(h);
        if (tbl.live.find(slot) == tbl.live.end() || slot->fd < 0) {
            SetLastError(ERROR_INVALID_HANDLE);
            return FALSE;
        }
        fd = slot->fd;
    }
    const ssize_t n = ::write(fd, buf, to_write);
    if (n < 0) {
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    if (out_written) *out_written = static_cast<DWORD>(n);
    return TRUE;
}

inline FILE* _wfopen(const wchar_t* path, const wchar_t* mode) {
    if (!path || !mode) return nullptr;
    std::string p = win32_compat_detail::wide_to_utf8_str(path);
    for (char& c : p) {
        if (c == '\\') c = '/';
    }
    const std::string m = win32_compat_detail::wide_to_utf8_str(mode);
    return std::fopen(p.c_str(), m.c_str());
}

struct FILETIME {
    DWORD dwLowDateTime;
    DWORD dwHighDateTime;
};

inline void GetSystemTimePreciseAsFileTime(FILETIME* ft) noexcept {
    if (!ft) return;
    struct timespec ts {};
    ::clock_gettime(CLOCK_REALTIME, &ts);
    const uint64_t ticks =
        116444736000000000ULL + static_cast<uint64_t>(ts.tv_sec) * 10000000ULL + static_cast<uint64_t>(ts.tv_nsec) / 100ULL;
    ft->dwLowDateTime = static_cast<DWORD>(ticks & 0xFFFFFFFFULL);
    ft->dwHighDateTime = static_cast<DWORD>(ticks >> 32);
}

inline BOOL GetProcessTimes(HANDLE, FILETIME* creation, FILETIME* exit_time, FILETIME* kernel, FILETIME* user) noexcept {
    if (!creation || !exit_time || !kernel || !user) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    static const FILETIME s_start = [] {
        FILETIME ft{};
        GetSystemTimePreciseAsFileTime(&ft);
        return ft;
    }();
    *creation = s_start;
    *exit_time = {0, 0};
    *kernel = {0, 0};
    *user = {0, 0};
    return TRUE;
}

enum GET_FILEEX_INFO_LEVELS {
    GetFileExInfoStandard = 0,
};

struct WIN32_FILE_ATTRIBUTE_DATA {
    DWORD dwFileAttributes;
    FILETIME ftCreationTime;
    FILETIME ftLastAccessTime;
    FILETIME ftLastWriteTime;
    DWORD nFileSizeHigh;
    DWORD nFileSizeLow;
};

inline constexpr DWORD FILE_ATTRIBUTE_DIRECTORY = 0x10u;
inline constexpr DWORD FILE_ATTRIBUTE_NORMAL = 0x80u;

inline BOOL GetFileAttributesExA(LPCSTR path, GET_FILEEX_INFO_LEVELS level, LPVOID info) noexcept {
    if (!path || level != GetFileExInfoStandard || !info) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    struct stat st {};
    if (::stat(path, &st) != 0) {
        SetLastError(errno == ENOENT ? ERROR_FILE_NOT_FOUND : ERROR_PATH_NOT_FOUND);
        return FALSE;
    }
    auto* out = static_cast<WIN32_FILE_ATTRIBUTE_DATA*>(info);
    std::memset(out, 0, sizeof(*out));
    out->dwFileAttributes = S_ISDIR(st.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
    const uint64_t mtime_ticks = 116444736000000000ULL + static_cast<uint64_t>(st.st_mtime) * 10000000ULL;
    out->ftLastWriteTime.dwLowDateTime = static_cast<DWORD>(mtime_ticks & 0xFFFFFFFFULL);
    out->ftLastWriteTime.dwHighDateTime = static_cast<DWORD>(mtime_ticks >> 32);
    out->ftCreationTime = out->ftLastWriteTime;
    out->ftLastAccessTime = out->ftLastWriteTime;
    const uint64_t sz = static_cast<uint64_t>(st.st_size);
    out->nFileSizeLow = static_cast<DWORD>(sz & 0xFFFFFFFFULL);
    out->nFileSizeHigh = static_cast<DWORD>(sz >> 32);
    return TRUE;
}

inline BOOL GetFileAttributesExW(LPCWSTR path, GET_FILEEX_INFO_LEVELS level, LPVOID info) noexcept {
    if (!path) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    const std::string utf8 = win32_compat_detail::wide_to_utf8_str(path);
    return GetFileAttributesExA(utf8.c_str(), level, info);
}

inline BOOL GetFileAttributesExW(LPCSTR path, GET_FILEEX_INFO_LEVELS level, LPVOID info) noexcept {
    return GetFileAttributesExA(path, level, info);
}

inline HMODULE LoadLibraryA(LPCSTR) noexcept { SetLastError(ERROR_FILE_NOT_FOUND); return nullptr; }
inline HMODULE LoadLibraryW(LPCWSTR) noexcept { SetLastError(ERROR_FILE_NOT_FOUND); return nullptr; }
inline HMODULE LoadLibraryExA(LPCSTR, HANDLE, DWORD) noexcept { SetLastError(ERROR_FILE_NOT_FOUND); return nullptr; }
inline HMODULE GetModuleHandleA(LPCSTR) noexcept { SetLastError(ERROR_FILE_NOT_FOUND); return nullptr; }
inline HMODULE GetModuleHandleW(LPCWSTR) noexcept { SetLastError(ERROR_FILE_NOT_FOUND); return nullptr; }
inline DWORD GetModuleFileNameW(HMODULE, LPWSTR, DWORD) noexcept { return 0; }
inline BOOL FreeLibrary(HMODULE) noexcept { return FALSE; }
inline BOOL DisableThreadLibraryCalls(HMODULE) noexcept { return TRUE; }

inline BOOL VirtualProtect(LPVOID addr, SIZE_T size, DWORD new_protect, PDWORD old_protect) noexcept {
    if (!addr || size == 0 || !old_protect) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    *old_protect = PAGE_READWRITE;
    const uintptr_t page = static_cast<uintptr_t>(::sysconf(_SC_PAGESIZE));
    const uintptr_t base = reinterpret_cast<uintptr_t>(addr) & ~(page - 1);
    const size_t span = ((reinterpret_cast<uintptr_t>(addr) + size + page - 1) & ~(page - 1)) - base;
    return ::mprotect(reinterpret_cast<void*>(base), span, win32_compat_detail::page_prot_to_mmap(new_protect)) == 0
               ? TRUE
               : FALSE;
}

inline BOOL FlushInstructionCache(HANDLE, LPCVOID addr, SIZE_T size) noexcept {
    if (addr && size > 0) {
        auto* begin = const_cast<char*>(static_cast<const char*>(addr));
        __builtin___clear_cache(begin, begin + size);
    }
    return TRUE;
}

// ---- Process/Thread affinity, FindFirstFileExW, Temp/ACP, CommandLineToArgvW & POSIX env (Block 5A) -------------

inline constexpr DWORD DLL_PROCESS_DETACH = 0;
inline constexpr LSTATUS ERROR_GEN_FAILURE = 31;
inline constexpr LSTATUS ERROR_NO_DATA = 232;
inline constexpr DWORD ERROR_NO_MORE_FILES = 18;
inline constexpr int _O_BINARY = 0;

using KAFFINITY = ULONG_PTR;
using PDWORD_PTR = DWORD_PTR*;
using PTP_POOL = void*;

struct GROUP_AFFINITY {
    KAFFINITY Mask;
    WORD Group;
    WORD Reserved[3];
};
using PGROUP_AFFINITY = GROUP_AFFINITY*;

namespace win32_compat_detail {
inline DWORD_PTR cpuset_to_mask(const cpu_set_t& set) noexcept {
    DWORD_PTR mask = 0;
    const size_t bits = sizeof(DWORD_PTR) * 8;
    for (size_t cpu = 0; cpu < bits && cpu < CPU_SETSIZE; ++cpu) {
        if (CPU_ISSET(cpu, &set)) mask |= (DWORD_PTR{1} << cpu);
    }
    return mask;
}
inline void mask_to_cpuset(DWORD_PTR mask, cpu_set_t& set) noexcept {
    CPU_ZERO(&set);
    const size_t bits = sizeof(DWORD_PTR) * 8;
    for (size_t cpu = 0; cpu < bits && cpu < CPU_SETSIZE; ++cpu) {
        if (mask & (DWORD_PTR{1} << cpu)) CPU_SET(cpu, &set);
    }
}
inline bool resolve_pthread(HANDLE h, pthread_t& out) noexcept {
    if (h == GetCurrentThread()) {
        out = ::pthread_self();
        return true;
    }
    if (!h || h == INVALID_HANDLE_VALUE) return false;
    auto& tbl = handle_table();
    std::lock_guard<std::mutex> lock(tbl.mu);
    auto* slot = static_cast<HandleSlot*>(h);
    auto it = tbl.live.find(slot);
    if (it == tbl.live.end() || !(*it)->thread_state) return false;
    auto st = (*it)->thread_state;
    if (st->finished.load(std::memory_order_acquire)) return false;
    std::lock_guard<std::mutex> ptl(st->pt_mu);
    if (!st->has_pt) return false;
    out = st->pt;
    return true;
}
inline DWORD_PTR initial_process_mask() noexcept {
    static const DWORD_PTR s_sys = [] {
        cpu_set_t set;
        CPU_ZERO(&set);
        if (::sched_getaffinity(0, sizeof(set), &set) != 0) return DWORD_PTR{1};
        const DWORD_PTR m = cpuset_to_mask(set);
        return m ? m : DWORD_PTR{1};
    }();
    return s_sys;
}
}  // namespace win32_compat_detail

inline WORD GetActiveProcessorGroupCount() noexcept { return 1; }

inline BOOL GetProcessAffinityMask(HANDLE proc, PDWORD_PTR proc_mask, PDWORD_PTR sys_mask) noexcept {
    if (proc != GetCurrentProcess() || !proc_mask || !sys_mask) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    cpu_set_t set;
    CPU_ZERO(&set);
    if (::sched_getaffinity(0, sizeof(set), &set) != 0) {
        SetLastError(ERROR_GEN_FAILURE);
        return FALSE;
    }
    *proc_mask = win32_compat_detail::cpuset_to_mask(set);
    *sys_mask = win32_compat_detail::initial_process_mask();
    return TRUE;
}

inline BOOL SetProcessAffinityMask(HANDLE proc, DWORD_PTR mask) noexcept {
    if (proc != GetCurrentProcess()) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    DWORD_PTR sys = win32_compat_detail::initial_process_mask();
    if (mask == 0 || (mask & ~sys) != 0) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    cpu_set_t set;
    win32_compat_detail::mask_to_cpuset(mask, set);
    if (::sched_setaffinity(0, sizeof(set), &set) != 0) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    return TRUE;
}

inline DWORD_PTR SetThreadAffinityMask(HANDLE thread, DWORD_PTR mask) noexcept {
    pthread_t pt{};
    if (!win32_compat_detail::resolve_pthread(thread, pt)) {
        SetLastError(ERROR_INVALID_HANDLE);
        return 0;
    }
    DWORD_PTR proc_mask = 0, sys_mask = 0;
    if (!GetProcessAffinityMask(GetCurrentProcess(), &proc_mask, &sys_mask)) return 0;
    if (mask == 0 || (mask & ~proc_mask) != 0) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return 0;
    }
    cpu_set_t old_set;
    CPU_ZERO(&old_set);
    if (::pthread_getaffinity_np(pt, sizeof(old_set), &old_set) != 0) {
        SetLastError(ERROR_INVALID_HANDLE);
        return 0;
    }
    const DWORD_PTR prev = win32_compat_detail::cpuset_to_mask(old_set);
    cpu_set_t new_set;
    win32_compat_detail::mask_to_cpuset(mask, new_set);
    if (::pthread_setaffinity_np(pt, sizeof(new_set), &new_set) != 0) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return 0;
    }
    return prev;
}

inline BOOL GetThreadGroupAffinity(HANDLE thread, PGROUP_AFFINITY aff) noexcept {
    if (!aff) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    pthread_t pt{};
    if (!win32_compat_detail::resolve_pthread(thread, pt)) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    cpu_set_t set;
    CPU_ZERO(&set);
    if (::pthread_getaffinity_np(pt, sizeof(set), &set) != 0) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    std::memset(aff, 0, sizeof(*aff));
    aff->Group = 0;
    aff->Mask = win32_compat_detail::cpuset_to_mask(set);
    return TRUE;
}

inline BOOL SetThreadGroupAffinity(HANDLE thread, const GROUP_AFFINITY* req, PGROUP_AFFINITY prev) noexcept {
    if (!req) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    if (req->Group != 0) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    const DWORD_PTR old = SetThreadAffinityMask(thread, req->Mask);
    if (!old) return FALSE;
    if (prev) {
        std::memset(prev, 0, sizeof(*prev));
        prev->Group = 0;
        prev->Mask = old;
    }
    return TRUE;
}

inline UINT GetACP() noexcept { return CP_UTF8; }

inline DWORD GetTempPathW(DWORD buf_len, LPWSTR buf) noexcept {
    const char* raw = std::getenv("TMPDIR");
    if (!raw || !*raw) raw = "/tmp";
    std::string dir(raw);
    if (dir.back() != '/') dir.push_back('/');
    const int needed = MultiByteToWideChar(CP_UTF8, 0, dir.c_str(), -1, nullptr, 0);
    if (needed <= 0) return 0;
    if (!buf || buf_len < static_cast<DWORD>(needed)) return static_cast<DWORD>(needed);
    MultiByteToWideChar(CP_UTF8, 0, dir.c_str(), -1, buf, static_cast<int>(buf_len));
    return static_cast<DWORD>(needed - 1);
}

inline int _pipe(int fds[2], unsigned int, int) noexcept { return ::pipe(fds); }

inline int _putenv_s(const char* name, const char* value) noexcept {
    if (!name || !*name) return EINVAL;
    if (!value || !*value) return ::unsetenv(name) == 0 ? 0 : errno;
    return ::setenv(name, value, 1) == 0 ? 0 : errno;
}

inline int _wputenv_s(const wchar_t* name, const wchar_t* value) noexcept {
    if (!name || !*name) return EINVAL;
    const std::string k = win32_compat_detail::wide_to_utf8_str(name);
    if (!value || !*value) return _putenv_s(k.c_str(), "");
    const std::string v = win32_compat_detail::wide_to_utf8_str(value);
    return _putenv_s(k.c_str(), v.c_str());
}

inline errno_t _wgetenv_s(size_t* out_len, wchar_t* buf, size_t buf_sz, const wchar_t* name) noexcept {
    if (!out_len || !name) return EINVAL;
    if ((!buf && buf_sz > 0) || (buf && buf_sz == 0)) return EINVAL;
    const std::string key = win32_compat_detail::wide_to_utf8_str(name);
    const char* val = std::getenv(key.c_str());
    if (!val) {
        *out_len = 0;
        if (buf && buf_sz > 0) buf[0] = L'\0';
        return 0;
    }
    const int needed = MultiByteToWideChar(CP_UTF8, 0, val, -1, nullptr, 0);
    if (needed <= 0) {
        *out_len = 0;
        return EINVAL;
    }
    *out_len = static_cast<size_t>(needed);
    if (!buf) return 0;
    if (buf_sz < static_cast<size_t>(needed)) {
        buf[0] = L'\0';
        return ERANGE;
    }
    MultiByteToWideChar(CP_UTF8, 0, val, -1, buf, static_cast<int>(buf_sz));
    return 0;
}

extern "C" char** environ;

namespace win32_compat_detail {
struct WideEnvStorage {
    std::mutex mu;
    std::vector<std::wstring> entries;
    std::vector<wchar_t*> ptrs;
};
inline wchar_t** current_linux_wenviron() {
    static auto* s = new WideEnvStorage();
    std::lock_guard<std::mutex> lock(s->mu);
    s->entries.clear();
    s->ptrs.clear();
    if (environ) {
        for (char** e = environ; *e; ++e) {
            const int n = MultiByteToWideChar(CP_UTF8, 0, *e, -1, nullptr, 0);
            std::wstring w(n > 0 ? static_cast<size_t>(n - 1) : 0, L'\0');
            if (n > 1) MultiByteToWideChar(CP_UTF8, 0, *e, -1, w.data(), n);
            s->entries.push_back(std::move(w));
        }
    }
    s->ptrs.reserve(s->entries.size() + 1);
    for (auto& w : s->entries) s->ptrs.push_back(w.data());
    s->ptrs.push_back(nullptr);
    return s->ptrs.data();
}
}  // namespace win32_compat_detail

// ---- FindFirstFileExW / FindNextFileW / FindClose ---------------------------------------------------------------

enum FINDEX_INFO_LEVELS {
    FindExInfoStandard = 0,
    FindExInfoBasic = 1,
};

enum FINDEX_SEARCH_OPS {
    FindExSearchNameMatch = 0,
    FindExSearchLimitToDirectories = 1,
};

struct WIN32_FIND_DATAW {
    DWORD dwFileAttributes;
    FILETIME ftCreationTime;
    FILETIME ftLastAccessTime;
    FILETIME ftLastWriteTime;
    DWORD nFileSizeHigh;
    DWORD nFileSizeLow;
    DWORD dwReserved0;
    DWORD dwReserved1;
    wchar_t cFileName[MAX_PATH];
    wchar_t cAlternateFileName[14];
};
using LPWIN32_FIND_DATAW = WIN32_FIND_DATAW*;

namespace win32_compat_detail {
struct PosixFindState {
    DIR* dir = nullptr;
    std::string dir_path;
    std::string pattern;
};
inline void fill_find_data(const std::string& dir_path, const char* name, WIN32_FIND_DATAW* out) noexcept {
    std::memset(out, 0, sizeof(*out));
    MultiByteToWideChar(CP_UTF8, 0, name, -1, out->cFileName, MAX_PATH);
    out->cFileName[MAX_PATH - 1] = L'\0';
    std::string full = dir_path;
    if (!full.empty() && full.back() != '/') full.push_back('/');
    full += name;
    struct stat st {};
    if (::stat(full.c_str(), &st) == 0) {
        out->dwFileAttributes = S_ISDIR(st.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
        const uint64_t ticks = 116444736000000000ULL + static_cast<uint64_t>(st.st_mtime) * 10000000ULL;
        out->ftLastWriteTime.dwLowDateTime = static_cast<DWORD>(ticks & 0xFFFFFFFFULL);
        out->ftLastWriteTime.dwHighDateTime = static_cast<DWORD>(ticks >> 32);
        out->ftCreationTime = out->ftLastWriteTime;
        out->ftLastAccessTime = out->ftLastWriteTime;
        const uint64_t sz = static_cast<uint64_t>(st.st_size);
        out->nFileSizeLow = static_cast<DWORD>(sz & 0xFFFFFFFFULL);
        out->nFileSizeHigh = static_cast<DWORD>(sz >> 32);
    } else {
        out->dwFileAttributes = FILE_ATTRIBUTE_NORMAL;
    }
}
}  // namespace win32_compat_detail

inline BOOL FindNextFileW(HANDLE h, LPWIN32_FIND_DATAW out) noexcept {
    if (!h || h == INVALID_HANDLE_VALUE || !out) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    win32_compat_detail::PosixFindState* fs = nullptr;
    {
        auto& tbl = win32_compat_detail::handle_table();
        std::lock_guard<std::mutex> lock(tbl.mu);
        auto* slot = static_cast<win32_compat_detail::HandleSlot*>(h);
        if (tbl.live.find(slot) == tbl.live.end() || !slot->find_state) {
            SetLastError(ERROR_INVALID_HANDLE);
            return FALSE;
        }
        fs = static_cast<win32_compat_detail::PosixFindState*>(slot->find_state);
    }
    while (struct dirent* ent = ::readdir(fs->dir)) {
        const std::string& pat = fs->pattern;
        bool matched = false;
        if (!pat.empty() && pat.back() == '.') {
            const std::string stem_pat = pat.substr(0, pat.size() - 1);
            matched = (std::strchr(ent->d_name, '.') == nullptr &&
                       ::fnmatch(stem_pat.c_str(), ent->d_name, FNM_CASEFOLD) == 0);
        } else {
            matched = (::fnmatch(pat.c_str(), ent->d_name, FNM_CASEFOLD) == 0);
        }
        if (matched) {
            win32_compat_detail::fill_find_data(fs->dir_path, ent->d_name, out);
            return TRUE;
        }
    }
    SetLastError(ERROR_NO_MORE_FILES);
    return FALSE;
}

inline BOOL FindClose(HANDLE h) noexcept {
    if (!h || h == INVALID_HANDLE_VALUE) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    win32_compat_detail::PosixFindState* fs = nullptr;
    win32_compat_detail::HandleSlot* slot = nullptr;
    {
        auto& tbl = win32_compat_detail::handle_table();
        std::lock_guard<std::mutex> lock(tbl.mu);
        auto* cand = static_cast<win32_compat_detail::HandleSlot*>(h);
        auto it = tbl.live.find(cand);
        if (it == tbl.live.end() || !cand->find_state) {
            SetLastError(ERROR_INVALID_HANDLE);
            return FALSE;
        }
        slot = *it;
        fs = static_cast<win32_compat_detail::PosixFindState*>(slot->find_state);
        tbl.live.erase(it);
    }
    if (fs->dir) ::closedir(fs->dir);
    delete fs;
    delete slot;
    return TRUE;
}

inline HANDLE FindFirstFileExW(LPCWSTR raw_pattern, FINDEX_INFO_LEVELS, LPVOID out_data, FINDEX_SEARCH_OPS, LPVOID,
                               DWORD) noexcept {
    if (!raw_pattern || !out_data) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return INVALID_HANDLE_VALUE;
    }
    std::string pat = win32_compat_detail::wide_to_utf8_str(raw_pattern);
    for (char& c : pat) if (c == '\\') c = '/';
    std::string dir_path = ".";
    std::string leaf = pat;
    const auto slash = pat.find_last_of('/');
    if (slash != std::string::npos) {
        dir_path = slash == 0 ? "/" : pat.substr(0, slash);
        leaf = pat.substr(slash + 1);
    }
    if (leaf == "*.*") leaf = "*";
    DIR* dir = ::opendir(dir_path.c_str());
    if (!dir) {
        SetLastError(errno == ENOENT ? ERROR_PATH_NOT_FOUND : ERROR_ACCESS_DENIED);
        return INVALID_HANDLE_VALUE;
    }
    auto* fs = new (std::nothrow) win32_compat_detail::PosixFindState{dir, dir_path, leaf};
    auto* slot = new (std::nothrow) win32_compat_detail::HandleSlot{};
    if (!fs || !slot) {
        ::closedir(dir);
        delete fs;
        delete slot;
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return INVALID_HANDLE_VALUE;
    }
    slot->find_state = fs;
    {
        auto& tbl = win32_compat_detail::handle_table();
        std::lock_guard<std::mutex> lock(tbl.mu);
        tbl.live.insert(slot);
    }
    if (!FindNextFileW(slot, static_cast<LPWIN32_FIND_DATAW>(out_data))) {
        FindClose(slot);
        SetLastError(ERROR_FILE_NOT_FOUND);
        return INVALID_HANDLE_VALUE;
    }
    return slot;
}

inline HANDLE FindFirstFileW(LPCWSTR pattern, LPWIN32_FIND_DATAW out_data) noexcept {
    return FindFirstFileExW(pattern, FindExInfoStandard, out_data, FindExSearchNameMatch, nullptr, 0);
}

inline LPWSTR* CommandLineToArgvW(LPCWSTR cmdline, int* out_argc) noexcept {
    if (!cmdline || !out_argc) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return nullptr;
    }
    std::vector<std::wstring> args;
    const wchar_t* p = cmdline;
    if (*p == L'"') {
        ++p;
        std::wstring a;
        while (*p && *p != L'"') a.push_back(*p++);
        if (*p == L'"') ++p;
        args.push_back(std::move(a));
    } else {
        std::wstring a;
        while (*p && *p != L' ' && *p != L'\t') a.push_back(*p++);
        args.push_back(std::move(a));
    }
    while (*p) {
        while (*p == L' ' || *p == L'\t') ++p;
        if (!*p) break;
        std::wstring a;
        bool in_quotes = false;
        while (*p) {
            size_t slashes = 0;
            while (*p == L'\\') { ++slashes; ++p; }
            if (*p == L'"') {
                a.append(slashes / 2, L'\\');
                if ((slashes % 2) == 0) {
                    in_quotes = !in_quotes;
                } else {
                    a.push_back(L'"');
                }
                ++p;
            } else {
                a.append(slashes, L'\\');
                if (!*p || (!in_quotes && (*p == L' ' || *p == L'\t'))) break;
                a.push_back(*p++);
            }
        }
        args.push_back(std::move(a));
    }
    size_t total = (args.size() + 1) * sizeof(LPWSTR);
    for (const auto& a : args) total += (a.size() + 1) * sizeof(wchar_t);
    auto* mem = static_cast<unsigned char*>(std::malloc(total));
    if (!mem) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return nullptr;
    }
    auto* ptrs = reinterpret_cast<LPWSTR*>(mem);
    auto* cur = reinterpret_cast<wchar_t*>(mem + (args.size() + 1) * sizeof(LPWSTR));
    for (size_t i = 0; i < args.size(); ++i) {
        ptrs[i] = cur;
        std::memcpy(cur, args[i].c_str(), (args[i].size() + 1) * sizeof(wchar_t));
        cur += args[i].size() + 1;
    }
    ptrs[args.size()] = nullptr;
    *out_argc = static_cast<int>(args.size());
    return ptrs;
}

inline void* LocalFree(void* h) noexcept {
    std::free(h);
    return nullptr;
}

#endif  // _WIN32
