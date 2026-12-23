// Minimal compatibility header for Xbox DirectStorage (dstorage_xs_abi.h, dstorage.cpp, dstorage_test.cpp) on Linux.
// Zero overhead and zero changes on _WIN32 builds.
#pragma once

#ifndef _WIN32

#include "win32_compat_fs.h"
#include "win32_compat_com.h"

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <mutex>
#include <thread>

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

using CHAR = char;
using WCHAR = wchar_t;
using UINT8 = uint8_t;
using UINT16 = uint16_t;
using PULONG_PTR = uintptr_t*;

// E_PENDING and E_HANDLE are already defined in win32_compat.h.
inline constexpr DWORD ERROR_HANDLE_EOF = 38;
inline constexpr DWORD ERROR_INVALID_ADDRESS = 487;
inline constexpr DWORD ERROR_INVALID_USER_BUFFER = 1784;
inline constexpr DWORD PAGE_WRITECOPY = 0x08u;
inline constexpr DWORD PAGE_EXECUTE_WRITECOPY = 0x80u;

inline constexpr DWORD HRESULT_FACILITY(HRESULT hr) noexcept {
    return (static_cast<uint32_t>(hr) >> 16) & 0x1FFFu;
}
inline constexpr DWORD HRESULT_CODE(HRESULT hr) noexcept {
    return static_cast<uint32_t>(hr) & 0xFFFFu;
}

inline uint64_t GetTickCount64() noexcept {
    using namespace std::chrono;
    return static_cast<uint64_t>(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
}

inline errno_t _wfopen_s(FILE** out, const wchar_t* path, const wchar_t* mode) noexcept {
    if (!out || !path || !mode) return EINVAL;
    *out = ::_wfopen(path, mode);
    return *out ? 0 : (errno ? errno : ENOENT);
}

template <size_t N>
inline errno_t wcsncpy_s(wchar_t (&dst)[N], const wchar_t* src, size_t count) noexcept {
    if (!src) {
        dst[0] = L'\0';
        return EINVAL;
    }
    const size_t limit = (count == _TRUNCATE || count >= N) ? (N - 1) : count;
    size_t i = 0;
    for (; i < limit && src[i] != L'\0'; ++i) dst[i] = src[i];
    dst[i] = L'\0';
    return 0;
}

inline HANDLE ReOpenFile(HANDLE h, DWORD access, DWORD share_mode, DWORD flags) noexcept {
    const int fd = win32_compat_fs_detail::handle_fd(h);
    if (fd < 0) {
        SetLastError(ERROR_INVALID_HANDLE);
        return INVALID_HANDLE_VALUE;
    }
    char link[64];
    std::snprintf(link, sizeof(link), "/proc/self/fd/%d", fd);
    char target[4096];
    const ssize_t n = ::readlink(link, target, sizeof(target) - 1);
    if (n <= 0) {
        SetLastError(ERROR_INVALID_HANDLE);
        return INVALID_HANDLE_VALUE;
    }
    target[n] = '\0';
    return CreateFileA(target, access, share_mode, nullptr, OPEN_EXISTING, flags, nullptr);
}

// ---- Minimal threadpool work (CreateThreadpoolWork / Submit / Wait / Close) -------------------------------------

struct LeonidaTpWork;
using PTP_WORK = LeonidaTpWork*;
using PTP_WORK_CALLBACK = void(CALLBACK*)(PTP_CALLBACK_INSTANCE, PVOID, PTP_WORK);

struct LeonidaTpWork {
    PTP_WORK_CALLBACK cb = nullptr;
    PVOID ctx = nullptr;
    std::mutex mu;
    std::condition_variable cv;
    bool busy = false;
    bool stop = false;
    bool pending = false;
    std::thread worker;
};

inline PTP_WORK CreateThreadpoolWork(PTP_WORK_CALLBACK cb, PVOID ctx, void*) noexcept {
    if (!cb) return nullptr;
    auto* w = new (std::nothrow) LeonidaTpWork();
    if (!w) return nullptr;
    w->cb = cb;
    w->ctx = ctx;
    w->worker = std::thread([w] {
        for (;;) {
            {
                std::unique_lock lock(w->mu);
                w->cv.wait(lock, [w] { return w->stop || w->pending; });
                if (w->stop && !w->pending) break;
                w->pending = false;
                w->busy = true;
            }
            w->cb(nullptr, w->ctx, w);
            {
                std::lock_guard lock(w->mu);
                w->busy = false;
            }
            w->cv.notify_all();
        }
    });
    return w;
}

inline void SubmitThreadpoolWork(PTP_WORK w) noexcept {
    if (!w) return;
    {
        std::lock_guard lock(w->mu);
        w->pending = true;
    }
    w->cv.notify_one();
}

inline void WaitForThreadpoolWorkCallbacks(PTP_WORK w, BOOL) noexcept {
    if (!w) return;
    std::unique_lock lock(w->mu);
    w->cv.wait(lock, [w] { return !w->pending && !w->busy; });
}

inline void CloseThreadpoolWork(PTP_WORK w) noexcept {
    if (!w) return;
    {
        std::lock_guard lock(w->mu);
        w->stop = true;
    }
    w->cv.notify_all();
    if (w->worker.joinable()) w->worker.join();
    delete w;
}

// ---- Minimal ID3D12Object / ID3D12DeviceChild / ID3D12Fence -----------------------------------------------------

struct ID3D12Object : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID guid, UINT* pDataSize, void* pData) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID guid, UINT DataSize, const void* pData) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(REFGUID guid, const IUnknown* pData) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetName(LPCWSTR Name) = 0;
};

struct ID3D12DeviceChild : public ID3D12Object {
    virtual HRESULT STDMETHODCALLTYPE GetDevice(REFIID riid, void** ppvDevice) = 0;
};

struct ID3D12Fence : public ID3D12DeviceChild {
    virtual UINT64 STDMETHODCALLTYPE GetCompletedValue() = 0;
    virtual HRESULT STDMETHODCALLTYPE SetEventOnCompletion(UINT64 Value, HANDLE hEvent) = 0;
    virtual HRESULT STDMETHODCALLTYPE Signal(UINT64 Value) = 0;
};

template <>
struct LeonidaUuidof<ID3D12Fence> {
    static inline constexpr GUID value = {
        0x0a753dcf, 0xc4d8, 0x4b91, {0xad, 0xf6, 0xbe, 0x5a, 0x60, 0xd9, 0x5a, 0x76}};
};

#endif  // _WIN32
