// Minimal Win32/NT compatibility header for porting Leonida shims to Linux/POSIX.
// On Windows (_WIN32), this simply includes <windows.h> with zero overhead.
#pragma once

#ifdef _WIN32
#include <windows.h>
#else

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <memory>
#include <mutex>
#include <new>
#include <shared_mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>

#include <sys/mman.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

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

struct HandleSlot {
    std::shared_ptr<PosixEvent> event;
    std::shared_ptr<std::atomic<DWORD>> thread_exit_code;
};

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
    delete victim;
    return TRUE;
}

inline constexpr DWORD STILL_ACTIVE = 259u;
using LPTHREAD_START_ROUTINE = DWORD(WINAPI*)(LPVOID);

inline HANDLE CreateThread(LPSECURITY_ATTRIBUTES, SIZE_T, LPTHREAD_START_ROUTINE start, LPVOID param, DWORD,
                           LPDWORD out_tid) noexcept {
    if (!start) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return nullptr;
    }
    auto ev = std::make_shared<win32_compat_detail::PosixEvent>(true, false);
    auto code = std::make_shared<std::atomic<DWORD>>(STILL_ACTIVE);
    auto* slot = new (std::nothrow) win32_compat_detail::HandleSlot{ev, code};
    if (!slot) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return nullptr;
    }
    {
        auto& tbl = win32_compat_detail::handle_table();
        std::lock_guard<std::mutex> lock(tbl.mu);
        tbl.live.insert(slot);
    }
    if (out_tid) *out_tid = 0;
    try {
        std::thread([start, param, ev, code]() {
            const DWORD rc = start(param);
            code->store(rc, std::memory_order_release);
            {
                std::lock_guard<std::mutex> lock(ev->mu);
                ev->signaled = true;
            }
            ev->cv.notify_all();
        }).detach();
    } catch (...) {
        CloseHandle(slot);
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return nullptr;
    }
    return slot;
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

#endif  // _WIN32
