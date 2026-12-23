// Minimal Win32 File / Directory / Volume / Heap / Time compatibility layer for Linux/POSIX.
// Included only when !_WIN32 by file_system.cpp, dstorage.cpp, io_trace.h, title_page_watch.h, and tests.
// Zero overhead and zero changes on _WIN32 builds.
#pragma once

#ifndef _WIN32

#include "win32_compat.h"

#include <cctype>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <cwchar>
#include <cwctype>
#include <string>

#include <fcntl.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>

#ifndef _ReturnAddress
#define _ReturnAddress() __builtin_return_address(0)
#endif

// ---- Additional scalar types & constants ------------------------------------------------------------------------

using LPBOOL = BOOL*;
using ULONGLONG = uint64_t;
using PCSTR = const char*;
using PCHAR = char*;
using ULONG_PTR = uintptr_t;

union ULARGE_INTEGER {
    struct {
        DWORD LowPart;
        DWORD HighPart;
    };
    ULONGLONG QuadPart;
};
using PULARGE_INTEGER = ULARGE_INTEGER*;

struct SYSTEMTIME {
    WORD wYear;
    WORD wMonth;
    WORD wDayOfWeek;
    WORD wDay;
    WORD wHour;
    WORD wMinute;
    WORD wSecond;
    WORD wMilliseconds;
};

struct SYSTEM_INFO {
    DWORD dwPageSize;
};

union FILE_SEGMENT_ELEMENT {
    PVOID Buffer;
    ULONGLONG Alignment;
};

using LPOVERLAPPED_COMPLETION_ROUTINE = void(CALLBACK*)(DWORD, DWORD, LPOVERLAPPED);
using LPPROGRESS_ROUTINE = DWORD(CALLBACK*)(LARGE_INTEGER, LARGE_INTEGER, LARGE_INTEGER, LARGE_INTEGER, DWORD, DWORD,
                                            HANDLE, HANDLE, LPVOID);

struct CREATEFILE2_EXTENDED_PARAMETERS {
    DWORD dwSize;
    DWORD dwFileAttributes;
    DWORD dwFileFlags;
    DWORD dwSecurityQosFlags;
    LPSECURITY_ATTRIBUTES lpSecurityAttributes;
    HANDLE hTemplateFile;
};
using LPCREATEFILE2_EXTENDED_PARAMETERS = CREATEFILE2_EXTENDED_PARAMETERS*;

using PCOPYFILE2_PROGRESS_ROUTINE = int(CALLBACK*)(const void*, void*);
struct COPYFILE2_EXTENDED_PARAMETERS {
    DWORD dwSize;
    DWORD dwCopyFlags;
    BOOL* pfCancel;
    PCOPYFILE2_PROGRESS_ROUTINE pProgressRoutine;
    PVOID pvCallbackContext;
};

struct WIN32_FIND_DATAA {
    DWORD dwFileAttributes;
    FILETIME ftCreationTime;
    FILETIME ftLastAccessTime;
    FILETIME ftLastWriteTime;
    DWORD nFileSizeHigh;
    DWORD nFileSizeLow;
    DWORD dwReserved0;
    DWORD dwReserved1;
    char cFileName[MAX_PATH];
    char cAlternateFileName[14];
};
using LPWIN32_FIND_DATAA = WIN32_FIND_DATAA*;

// Error codes (ERROR_PATH_NOT_FOUND, ERROR_NOT_SUPPORTED, ERROR_ALREADY_EXISTS are in win32_compat.h)
inline constexpr DWORD ERROR_DIRECTORY = 267;
inline constexpr DWORD ERROR_DIR_NOT_EMPTY = 145;
inline constexpr DWORD ERROR_NOT_SAME_DEVICE = 17;
inline constexpr DWORD ERROR_CANNOT_MAKE = 82;
inline constexpr DWORD ERROR_IO_PENDING = 997;
inline constexpr DWORD ERROR_NOACCESS = 998;
inline constexpr DWORD ERROR_REQUEST_ABORTED = 1235;
inline constexpr DWORD ERROR_FILE_EXISTS = 80;
inline constexpr DWORD STATUS_PENDING = 0x00000103u;
inline constexpr DWORD EXCEPTION_ACCESS_VIOLATION = 0xC0000005u;
inline constexpr DWORD EXCEPTION_EXECUTE_HANDLER = 1;
inline constexpr DWORD EXCEPTION_CONTINUE_SEARCH = 0;

// File access / attribute / flag constants
inline constexpr DWORD INVALID_FILE_ATTRIBUTES = 0xFFFFFFFFu;
inline constexpr DWORD FILE_ATTRIBUTE_READONLY = 0x00000001u;
inline constexpr DWORD FILE_ATTRIBUTE_HIDDEN = 0x00000002u;
inline constexpr DWORD FILE_ATTRIBUTE_SYSTEM = 0x00000004u;
inline constexpr DWORD FILE_ATTRIBUTE_ARCHIVE = 0x00000020u;
inline constexpr DWORD FILE_ATTRIBUTE_REPARSE_POINT = 0x00000400u;

inline constexpr DWORD DELETE = 0x00010000u;
inline constexpr DWORD WRITE_DAC = 0x00040000u;
inline constexpr DWORD WRITE_OWNER = 0x00080000u;
inline constexpr DWORD MAXIMUM_ALLOWED = 0x02000000u;
inline constexpr DWORD GENERIC_ALL = 0x10000000u;
inline constexpr DWORD FILE_WRITE_DATA = 0x0002u;
inline constexpr DWORD FILE_APPEND_DATA = 0x0004u;
inline constexpr DWORD FILE_WRITE_EA = 0x0010u;
inline constexpr DWORD FILE_WRITE_ATTRIBUTES = 0x0100u;

inline constexpr DWORD PAGE_GUARD = 0x100u;
inline constexpr DWORD WRITE_WATCH_FLAG_RESET = 0x01u;
inline constexpr UINT CP_OEMCP = 1;

struct MEMORY_BASIC_INFORMATION {
    PVOID BaseAddress;
    PVOID AllocationBase;
    DWORD AllocationProtect;
    SIZE_T RegionSize;
    DWORD State;
    DWORD Protect;
    DWORD Type;
};

inline SIZE_T VirtualQuery(LPCVOID, MEMORY_BASIC_INFORMATION* info, SIZE_T len) noexcept {
    if (!info || len < sizeof(MEMORY_BASIC_INFORMATION)) return 0;
    std::memset(info, 0, sizeof(*info));
    return 0;
}

inline BOOL AreFileApisANSI() noexcept { return TRUE; }
inline void YieldProcessor() noexcept {
#if defined(__x86_64__) || defined(_M_X64)
    __builtin_ia32_pause();
#endif
}

inline constexpr DWORD COPY_FILE_FAIL_IF_EXISTS = 0x00000001u;
inline constexpr DWORD COPY_FILE_RESTARTABLE = 0x00000002u;
inline constexpr DWORD COPY_FILE_OPEN_SOURCE_FOR_WRITE = 0x00000004u;
inline constexpr DWORD COPY_FILE_ALLOW_DECRYPTED_DESTINATION = 0x00000008u;
inline constexpr DWORD COPY_FILE_COPY_SYMLINK = 0x00000800u;
inline constexpr DWORD COPY_FILE_NO_BUFFERING = 0x00001000u;

inline constexpr DWORD FILE_TYPE_UNKNOWN = 0;
inline constexpr DWORD FILE_TYPE_DISK = 1;
inline constexpr DWORD FILE_BEGIN = 0;
inline constexpr DWORD FILE_CURRENT = 1;
inline constexpr DWORD FILE_END = 2;
inline constexpr DWORD FILE_NAME_NORMALIZED = 0;

inline constexpr DWORD FILE_FLAG_BACKUP_SEMANTICS = 0x02000000u;

inline constexpr const wchar_t* LOCALE_NAME_INVARIANT = L"";
inline constexpr DWORD LCMAP_UPPERCASE = 0x00000200u;

// ---- Helpers ----------------------------------------------------------------------------------------------------

namespace win32_compat_fs_detail {

inline std::string norm_utf8(const char* path) {
    if (!path) return {};
    std::string out(path);
    for (char& c : out) if (c == '\\') c = '/';
    return out;
}

inline std::string norm_utf8_w(const wchar_t* path) {
    if (!path) return {};
    return norm_utf8(win32_compat_detail::wide_to_utf8_str(path).c_str());
}

inline DWORD errno_to_win32(int e) noexcept {
    switch (e) {
        case 0: return ERROR_SUCCESS;
        case ENOENT: return ERROR_FILE_NOT_FOUND;
        case ENOTDIR: return ERROR_PATH_NOT_FOUND;
        case EEXIST: return ERROR_ALREADY_EXISTS;
        case EACCES:
        case EPERM:
        case EROFS: return ERROR_ACCESS_DENIED;
        case ENOTEMPTY: return ERROR_DIR_NOT_EMPTY;
        case EXDEV: return ERROR_NOT_SAME_DEVICE;
        case EISDIR: return ERROR_ACCESS_DENIED;
        case EINVAL: return ERROR_INVALID_PARAMETER;
        case ENOMEM: return ERROR_NOT_ENOUGH_MEMORY;
        default: return ERROR_GEN_FAILURE;
    }
}

inline std::unordered_map<std::string, DWORD>& attr_overrides() {
    static auto* m = new std::unordered_map<std::string, DWORD>();
    return *m;
}

inline DWORD stat_to_attrs(const struct stat& st, const std::string& path) noexcept {
    DWORD attrs = 0;
    if (S_ISDIR(st.st_mode)) attrs |= FILE_ATTRIBUTE_DIRECTORY;
    else attrs |= FILE_ATTRIBUTE_NORMAL;
    if (S_ISLNK(st.st_mode)) attrs |= FILE_ATTRIBUTE_REPARSE_POINT;
    if (!S_ISDIR(st.st_mode) && (st.st_mode & 0222) == 0) attrs |= FILE_ATTRIBUTE_READONLY;
    const auto slash = path.find_last_of('/');
    const std::string leaf = slash == std::string::npos ? path : path.substr(slash + 1);
    if (leaf.size() > 1 && leaf[0] == '.' && leaf != "..") attrs |= FILE_ATTRIBUTE_HIDDEN;
    auto& ov = attr_overrides();
    if (auto it = ov.find(path); it != ov.end()) {
        attrs |= (it->second & FILE_ATTRIBUTE_HIDDEN);
    }
    return attrs;
}

inline int handle_fd(HANDLE h) noexcept {
    if (!h || h == INVALID_HANDLE_VALUE) return -1;
    auto& tbl = win32_compat_detail::handle_table();
    std::lock_guard<std::mutex> lock(tbl.mu);
    auto* slot = static_cast<win32_compat_detail::HandleSlot*>(h);
    if (tbl.live.find(slot) == tbl.live.end()) return -1;
    return slot->fd;
}

inline bool copy_posix_file(const std::string& src, const std::string& dst, bool fail_if_exists, BOOL* cancel) noexcept {
    if (cancel && *cancel) {
        SetLastError(ERROR_REQUEST_ABORTED);
        return false;
    }
    struct stat st {};
    if (::stat(src.c_str(), &st) != 0) {
        SetLastError(errno_to_win32(errno));
        return false;
    }
    if (S_ISDIR(st.st_mode)) {
        SetLastError(ERROR_ACCESS_DENIED);
        return false;
    }
    const int in_fd = ::open(src.c_str(), O_RDONLY);
    if (in_fd < 0) {
        SetLastError(errno_to_win32(errno));
        return false;
    }
    const int out_flags = O_WRONLY | O_CREAT | (fail_if_exists ? O_EXCL : O_TRUNC);
    const int out_fd = ::open(dst.c_str(), out_flags, (st.st_mode & 0777) | 0200);
    if (out_fd < 0) {
        const int e = errno;
        ::close(in_fd);
        SetLastError(e == EEXIST ? ERROR_FILE_EXISTS : errno_to_win32(e));
        return false;
    }
    char buf[65536];
    for (;;) {
        if (cancel && *cancel) {
            ::close(in_fd);
            ::close(out_fd);
            ::unlink(dst.c_str());
            SetLastError(ERROR_REQUEST_ABORTED);
            return false;
        }
        const ssize_t n = ::read(in_fd, buf, sizeof(buf));
        if (n == 0) break;
        if (n < 0) {
            if (errno == EINTR) continue;
            const int e = errno;
            ::close(in_fd);
            ::close(out_fd);
            SetLastError(errno_to_win32(e));
            return false;
        }
        ssize_t off = 0;
        while (off < n) {
            const ssize_t w = ::write(out_fd, buf + off, static_cast<size_t>(n - off));
            if (w < 0) {
                if (errno == EINTR) continue;
                const int e = errno;
                ::close(in_fd);
                ::close(out_fd);
                SetLastError(errno_to_win32(e));
                return false;
            }
            off += w;
        }
    }
    ::close(in_fd);
    ::close(out_fd);
    // Preserve read-only bit from source if set.
    if ((st.st_mode & 0222) == 0) ::chmod(dst.c_str(), st.st_mode & 0777);
    return true;
}

}  // namespace win32_compat_fs_detail

// ---- Heap (used by title_page_watch.h) --------------------------------------------------------------------------

inline HANDLE HeapCreate(DWORD, SIZE_T, SIZE_T) noexcept { return reinterpret_cast<HANDLE>(uintptr_t{1}); }
inline HANDLE GetProcessHeap() noexcept { return reinterpret_cast<HANDLE>(uintptr_t{1}); }
inline LPVOID HeapAlloc(HANDLE, DWORD, SIZE_T bytes) noexcept { return std::malloc(bytes ? bytes : 1); }
inline BOOL HeapFree(HANDLE, DWORD, LPVOID ptr) noexcept {
    std::free(ptr);
    return TRUE;
}

// ---- System / Time / Locale / Env -------------------------------------------------------------------------------

inline void GetSystemInfo(SYSTEM_INFO* info) noexcept {
    if (!info) return;
    info->dwPageSize = static_cast<DWORD>(::sysconf(_SC_PAGESIZE));
}

inline void GetSystemTime(SYSTEMTIME* out) noexcept {
    if (!out) return;
    struct timespec ts {};
    ::clock_gettime(CLOCK_REALTIME, &ts);
    struct tm gmt {};
    ::gmtime_r(&ts.tv_sec, &gmt);
    out->wYear = static_cast<WORD>(gmt.tm_year + 1900);
    out->wMonth = static_cast<WORD>(gmt.tm_mon + 1);
    out->wDayOfWeek = static_cast<WORD>(gmt.tm_wday);
    out->wDay = static_cast<WORD>(gmt.tm_mday);
    out->wHour = static_cast<WORD>(gmt.tm_hour);
    out->wMinute = static_cast<WORD>(gmt.tm_min);
    out->wSecond = static_cast<WORD>(gmt.tm_sec);
    out->wMilliseconds = static_cast<WORD>(ts.tv_nsec / 1000000L);
}

inline void GetLocalTime(SYSTEMTIME* out) noexcept {
    if (!out) return;
    struct timespec ts {};
    ::clock_gettime(CLOCK_REALTIME, &ts);
    struct tm loc {};
    ::localtime_r(&ts.tv_sec, &loc);
    out->wYear = static_cast<WORD>(loc.tm_year + 1900);
    out->wMonth = static_cast<WORD>(loc.tm_mon + 1);
    out->wDayOfWeek = static_cast<WORD>(loc.tm_wday);
    out->wDay = static_cast<WORD>(loc.tm_mday);
    out->wHour = static_cast<WORD>(loc.tm_hour);
    out->wMinute = static_cast<WORD>(loc.tm_min);
    out->wSecond = static_cast<WORD>(loc.tm_sec);
    out->wMilliseconds = static_cast<WORD>(ts.tv_nsec / 1000000L);
}

inline BOOL FileTimeToSystemTime(const FILETIME* ft, SYSTEMTIME* out) noexcept {
    if (!ft || !out) return FALSE;
    const uint64_t ticks = (static_cast<uint64_t>(ft->dwHighDateTime) << 32) | ft->dwLowDateTime;
    constexpr uint64_t kEpochDiff = 116444736000000000ULL;
    const uint64_t rel = ticks > kEpochDiff ? ticks - kEpochDiff : 0;
    const time_t secs = static_cast<time_t>(rel / 10000000ULL);
    struct tm gmt {};
    if (!::gmtime_r(&secs, &gmt)) return FALSE;
    out->wYear = static_cast<WORD>(gmt.tm_year + 1900);
    out->wMonth = static_cast<WORD>(gmt.tm_mon + 1);
    out->wDayOfWeek = static_cast<WORD>(gmt.tm_wday);
    out->wDay = static_cast<WORD>(gmt.tm_mday);
    out->wHour = static_cast<WORD>(gmt.tm_hour);
    out->wMinute = static_cast<WORD>(gmt.tm_min);
    out->wSecond = static_cast<WORD>(gmt.tm_sec);
    out->wMilliseconds = static_cast<WORD>((rel % 10000000ULL) / 10000ULL);
    return TRUE;
}

inline int LCMapStringEx(LPCWSTR, DWORD flags, LPCWSTR src, int cch_src, LPWSTR dst, int cch_dst, void*, void*,
                         intptr_t) noexcept {
    if (!src || !dst || cch_src < 0 || cch_dst < cch_src) return 0;
    for (int i = 0; i < cch_src; ++i) {
        dst[i] = (flags & LCMAP_UPPERCASE) ? static_cast<wchar_t>(std::towupper(src[i])) : src[i];
    }
    return cch_src;
}

inline DWORD GetFullPathNameW(LPCWSTR name, DWORD buf_len, LPWSTR buf, LPWSTR* file_part) noexcept {
    if (!name) return 0;
    const std::string norm = win32_compat_fs_detail::norm_utf8_w(name);
    const std::filesystem::path p = std::filesystem::path(norm).lexically_normal();
    const std::string full = p.is_absolute() ? p.string() : (std::filesystem::current_path() / p).lexically_normal().string();
    const int needed = MultiByteToWideChar(CP_UTF8, 0, full.c_str(), -1, nullptr, 0);
    if (needed <= 0) return 0;
    if (!buf || buf_len < static_cast<DWORD>(needed)) return static_cast<DWORD>(needed);
    MultiByteToWideChar(CP_UTF8, 0, full.c_str(), -1, buf, static_cast<int>(buf_len));
    if (file_part) {
        wchar_t* slash = std::wcsrchr(buf, L'/');
        *file_part = slash ? slash + 1 : buf;
    }
    return static_cast<DWORD>(needed - 1);
}

// ---- File I/O / Handle info -------------------------------------------------------------------------------------

inline HANDLE CreateFile2(LPCWSTR path, DWORD access, DWORD share, DWORD disp,
                          LPCREATEFILE2_EXTENDED_PARAMETERS params) noexcept {
    return CreateFileW(path, access, share, params ? params->lpSecurityAttributes : nullptr, disp,
                       params ? (params->dwFileAttributes | params->dwFileFlags) : 0,
                       params ? params->hTemplateFile : nullptr);
}
inline HANDLE CreateFile2(LPCSTR path, DWORD access, DWORD share, DWORD disp,
                          LPCREATEFILE2_EXTENDED_PARAMETERS params) noexcept {
    return CreateFileA(path, access, share, params ? params->lpSecurityAttributes : nullptr, disp,
                       params ? (params->dwFileAttributes | params->dwFileFlags) : 0,
                       params ? params->hTemplateFile : nullptr);
}

inline BOOL FlushFileBuffers(HANDLE h) noexcept {
    const int fd = win32_compat_fs_detail::handle_fd(h);
    if (fd < 0) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    if (::fsync(fd) != 0) {
        SetLastError(win32_compat_fs_detail::errno_to_win32(errno));
        return FALSE;
    }
    return TRUE;
}

inline DWORD GetFileType(HANDLE h) noexcept {
    const int fd = win32_compat_fs_detail::handle_fd(h);
    if (fd < 0) return FILE_TYPE_UNKNOWN;
    struct stat st {};
    if (::fstat(fd, &st) != 0) return FILE_TYPE_UNKNOWN;
    return S_ISREG(st.st_mode) ? FILE_TYPE_DISK : FILE_TYPE_UNKNOWN;
}

inline BOOL GetFileSizeEx(HANDLE h, LARGE_INTEGER* out_size) noexcept {
    if (!out_size) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    const int fd = win32_compat_fs_detail::handle_fd(h);
    if (fd < 0) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    struct stat st {};
    if (::fstat(fd, &st) != 0) {
        SetLastError(win32_compat_fs_detail::errno_to_win32(errno));
        return FALSE;
    }
    out_size->QuadPart = static_cast<int64_t>(st.st_size);
    return TRUE;
}

inline BOOL SetFilePointerEx(HANDLE h, LARGE_INTEGER dist, LARGE_INTEGER* new_pos, DWORD method) noexcept {
    const int fd = win32_compat_fs_detail::handle_fd(h);
    if (fd < 0) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    int whence = SEEK_SET;
    if (method == FILE_CURRENT) whence = SEEK_CUR;
    else if (method == FILE_END) whence = SEEK_END;
    const off_t res = ::lseek(fd, static_cast<off_t>(dist.QuadPart), whence);
    if (res < 0) {
        SetLastError(win32_compat_fs_detail::errno_to_win32(errno));
        return FALSE;
    }
    if (new_pos) new_pos->QuadPart = static_cast<int64_t>(res);
    return TRUE;
}

inline DWORD GetFinalPathNameByHandleW(HANDLE h, LPWSTR buf, DWORD buf_len, DWORD) noexcept {
    const int fd = win32_compat_fs_detail::handle_fd(h);
    if (fd < 0) {
        SetLastError(ERROR_INVALID_HANDLE);
        return 0;
    }
    char link[64];
    std::snprintf(link, sizeof(link), "/proc/self/fd/%d", fd);
    char target[4096];
    const ssize_t n = ::readlink(link, target, sizeof(target) - 1);
    if (n <= 0) {
        SetLastError(ERROR_FILE_NOT_FOUND);
        return 0;
    }
    target[n] = '\0';
    const int needed = MultiByteToWideChar(CP_UTF8, 0, target, -1, nullptr, 0);
    if (needed <= 0) return 0;
    if (!buf || buf_len < static_cast<DWORD>(needed)) return static_cast<DWORD>(needed);
    MultiByteToWideChar(CP_UTF8, 0, target, -1, buf, static_cast<int>(buf_len));
    return static_cast<DWORD>(needed - 1);
}

inline BOOL GetOverlappedResult(HANDLE, LPOVERLAPPED ov, LPDWORD bytes, BOOL) noexcept {
    if (!ov) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    if (bytes) *bytes = static_cast<DWORD>(ov->InternalHigh);
    return ov->Internal == 0 ? TRUE : FALSE;
}

inline BOOL ReadFileEx(HANDLE h, LPVOID buf, DWORD bytes, LPOVERLAPPED ov,
                       LPOVERLAPPED_COMPLETION_ROUTINE routine) noexcept {
    DWORD got = 0;
    if (ov) {
        LARGE_INTEGER pos{};
        pos.QuadPart = static_cast<int64_t>((static_cast<uint64_t>(ov->OffsetHigh) << 32) | ov->Offset);
        SetFilePointerEx(h, pos, nullptr, FILE_BEGIN);
    }
    const BOOL ok = ReadFile(h, buf, bytes, &got, nullptr);
    const DWORD err = ok ? 0 : GetLastError();
    if (ov) {
        ov->Internal = err;
        ov->InternalHigh = got;
    }
    if (routine) routine(err, got, ov);
    return ok;
}

inline BOOL ReadFileScatter(HANDLE h, FILE_SEGMENT_ELEMENT segments[], DWORD bytes, LPDWORD, LPOVERLAPPED ov) noexcept {
    if (!segments) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    const DWORD page = static_cast<DWORD>(::sysconf(_SC_PAGESIZE));
    if (ov) {
        LARGE_INTEGER pos{};
        pos.QuadPart = static_cast<int64_t>((static_cast<uint64_t>(ov->OffsetHigh) << 32) | ov->Offset);
        SetFilePointerEx(h, pos, nullptr, FILE_BEGIN);
    }
    DWORD left = bytes;
    DWORD idx = 0;
    DWORD total = 0;
    while (left > 0) {
        const DWORD chunk = left < page ? left : page;
        DWORD got = 0;
        if (!ReadFile(h, segments[idx++].Buffer, chunk, &got, nullptr)) return FALSE;
        total += got;
        if (got < chunk) break;
        left -= got;
    }
    if (ov) {
        ov->Internal = 0;
        ov->InternalHigh = total;
    }
    return TRUE;
}

// ---- Attributes / Find / Dir / Delete / Move / Copy / Disk space -----------------------------------------------

inline DWORD GetFileAttributesA(LPCSTR path) noexcept {
    if (!path) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return INVALID_FILE_ATTRIBUTES;
    }
    const std::string p = win32_compat_fs_detail::norm_utf8(path);
    struct stat st {};
    if (::stat(p.c_str(), &st) != 0) {
        SetLastError(errno == ENOENT ? win32_compat_detail::missing_path_error(p)
                                     : win32_compat_fs_detail::errno_to_win32(errno));
        return INVALID_FILE_ATTRIBUTES;
    }
    return win32_compat_fs_detail::stat_to_attrs(st, p);
}
inline DWORD GetFileAttributesW(LPCWSTR path) noexcept {
    if (!path) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return INVALID_FILE_ATTRIBUTES;
    }
    return GetFileAttributesA(win32_compat_fs_detail::norm_utf8_w(path).c_str());
}
inline DWORD GetFileAttributesW(LPCSTR path) noexcept { return GetFileAttributesA(path); }

inline BOOL SetFileAttributesA(LPCSTR path, DWORD attrs) noexcept {
    if (!path) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    const std::string p = win32_compat_fs_detail::norm_utf8(path);
    struct stat st {};
    if (::stat(p.c_str(), &st) != 0) {
        SetLastError(errno == ENOENT ? win32_compat_detail::missing_path_error(p)
                                     : win32_compat_fs_detail::errno_to_win32(errno));
        return FALSE;
    }
    if (S_ISDIR(st.st_mode)) {
        auto& ov = win32_compat_fs_detail::attr_overrides();
        if (attrs & FILE_ATTRIBUTE_HIDDEN) ov[p] = FILE_ATTRIBUTE_HIDDEN;
        else ov.erase(p);
    } else {
        mode_t mode = st.st_mode & 0777;
        if (attrs & FILE_ATTRIBUTE_READONLY) mode &= static_cast<mode_t>(~0222);
        else mode |= 0200;
        if (::chmod(p.c_str(), mode) != 0) {
            SetLastError(win32_compat_fs_detail::errno_to_win32(errno));
            return FALSE;
        }
        auto& ov = win32_compat_fs_detail::attr_overrides();
        if (attrs & FILE_ATTRIBUTE_HIDDEN) ov[p] = FILE_ATTRIBUTE_HIDDEN;
        else ov.erase(p);
    }
    return TRUE;
}
inline BOOL SetFileAttributesW(LPCWSTR path, DWORD attrs) noexcept {
    if (!path) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    return SetFileAttributesA(win32_compat_fs_detail::norm_utf8_w(path).c_str(), attrs);
}
inline BOOL SetFileAttributesW(LPCSTR path, DWORD attrs) noexcept { return SetFileAttributesA(path, attrs); }

inline HANDLE FindFirstFileW(LPCSTR pattern, LPWIN32_FIND_DATAW out) noexcept {
    if (!pattern || !out) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return INVALID_HANDLE_VALUE;
    }
    const int n = MultiByteToWideChar(CP_UTF8, 0, pattern, -1, nullptr, 0);
    if (n <= 0) return INVALID_HANDLE_VALUE;
    std::wstring w(static_cast<size_t>(n - 1), L'\0');
    if (n > 1) MultiByteToWideChar(CP_UTF8, 0, pattern, -1, w.data(), n);
    return FindFirstFileW(w.c_str(), out);
}

inline HANDLE FindFirstFileExA(LPCSTR pattern, FINDEX_INFO_LEVELS level, LPVOID out, FINDEX_SEARCH_OPS op,
                               LPVOID filter, DWORD flags) noexcept {
    if (!pattern || !out) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return INVALID_HANDLE_VALUE;
    }
    const int n = MultiByteToWideChar(CP_UTF8, 0, pattern, -1, nullptr, 0);
    std::wstring w(n > 0 ? static_cast<size_t>(n - 1) : 0, L'\0');
    if (n > 1) MultiByteToWideChar(CP_UTF8, 0, pattern, -1, w.data(), n);
    WIN32_FIND_DATAW wd{};
    HANDLE h = FindFirstFileExW(w.c_str(), level, &wd, op, filter, flags);
    if (h != INVALID_HANDLE_VALUE) {
        auto* a = static_cast<LPWIN32_FIND_DATAA>(out);
        std::memset(a, 0, sizeof(*a));
        a->dwFileAttributes = wd.dwFileAttributes;
        a->ftCreationTime = wd.ftCreationTime;
        a->ftLastAccessTime = wd.ftLastAccessTime;
        a->ftLastWriteTime = wd.ftLastWriteTime;
        a->nFileSizeHigh = wd.nFileSizeHigh;
        a->nFileSizeLow = wd.nFileSizeLow;
        WideCharToMultiByte(CP_UTF8, 0, wd.cFileName, -1, a->cFileName, MAX_PATH, nullptr, nullptr);
    }
    return h;
}
inline HANDLE FindFirstFileA(LPCSTR pattern, LPWIN32_FIND_DATAA out) noexcept {
    return FindFirstFileExA(pattern, FindExInfoStandard, out, FindExSearchNameMatch, nullptr, 0);
}

inline BOOL DeleteFileW(LPCSTR path) noexcept { return DeleteFileA(path); }
inline BOOL CreateDirectoryW(LPCSTR path, LPSECURITY_ATTRIBUTES sa) noexcept { return CreateDirectoryA(path, sa); }
inline BOOL RemoveDirectoryW(LPCSTR path) noexcept { return RemoveDirectoryA(path); }

inline BOOL CreateDirectoryExW(LPCWSTR, LPCWSTR path, LPSECURITY_ATTRIBUTES sa) noexcept {
    return CreateDirectoryW(path, sa);
}
inline BOOL CreateDirectoryExW(LPCWSTR, LPCSTR path, LPSECURITY_ATTRIBUTES sa) noexcept {
    return CreateDirectoryA(path, sa);
}
inline BOOL CreateDirectoryExW(LPCSTR, LPCSTR path, LPSECURITY_ATTRIBUTES sa) noexcept {
    return CreateDirectoryA(path, sa);
}
inline BOOL CreateDirectoryExA(LPCSTR, LPCSTR path, LPSECURITY_ATTRIBUTES sa) noexcept {
    return CreateDirectoryA(path, sa);
}

inline BOOL MoveFileW(LPCWSTR from, LPCWSTR to) noexcept { return MoveFileExW(from, to, MOVEFILE_COPY_ALLOWED); }
inline BOOL MoveFileW(LPCSTR from, LPCSTR to) noexcept { return MoveFileExA(from, to, MOVEFILE_COPY_ALLOWED); }

inline BOOL CopyFileExW(LPCWSTR from, LPCWSTR to, LPPROGRESS_ROUTINE, LPVOID, LPBOOL cancel, DWORD flags) noexcept {
    if (!from || !to) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    return win32_compat_fs_detail::copy_posix_file(win32_compat_fs_detail::norm_utf8_w(from),
                                                   win32_compat_fs_detail::norm_utf8_w(to),
                                                   (flags & COPY_FILE_FAIL_IF_EXISTS) != 0, cancel)
               ? TRUE
               : FALSE;
}
inline BOOL CopyFileExW(LPCSTR from, LPCSTR to, LPPROGRESS_ROUTINE, LPVOID, LPBOOL cancel, DWORD flags) noexcept {
    if (!from || !to) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    return win32_compat_fs_detail::copy_posix_file(win32_compat_fs_detail::norm_utf8(from),
                                                   win32_compat_fs_detail::norm_utf8(to),
                                                   (flags & COPY_FILE_FAIL_IF_EXISTS) != 0, cancel)
               ? TRUE
               : FALSE;
}

inline BOOL GetDiskFreeSpaceExA(LPCSTR dir, PULARGE_INTEGER avail, PULARGE_INTEGER total, PULARGE_INTEGER free_b) noexcept {
    struct statvfs vfs {};
    const std::string p = dir ? win32_compat_fs_detail::norm_utf8(dir) : ".";
    if (::statvfs(p.c_str(), &vfs) != 0) {
        SetLastError(win32_compat_fs_detail::errno_to_win32(errno));
        return FALSE;
    }
    const ULONGLONG block = static_cast<ULONGLONG>(vfs.f_frsize ? vfs.f_frsize : vfs.f_bsize);
    if (avail) avail->QuadPart = static_cast<ULONGLONG>(vfs.f_bavail) * block;
    if (total) total->QuadPart = static_cast<ULONGLONG>(vfs.f_blocks) * block;
    if (free_b) free_b->QuadPart = static_cast<ULONGLONG>(vfs.f_bfree) * block;
    return TRUE;
}
inline BOOL GetDiskFreeSpaceExW(LPCWSTR dir, PULARGE_INTEGER avail, PULARGE_INTEGER total, PULARGE_INTEGER free_b) noexcept {
    if (!dir) return GetDiskFreeSpaceExA(nullptr, avail, total, free_b);
    return GetDiskFreeSpaceExA(win32_compat_fs_detail::norm_utf8_w(dir).c_str(), avail, total, free_b);
}
inline BOOL GetDiskFreeSpaceExW(LPCSTR dir, PULARGE_INTEGER avail, PULARGE_INTEGER total, PULARGE_INTEGER free_b) noexcept {
    return GetDiskFreeSpaceExA(dir, avail, total, free_b);
}
inline BOOL GetDiskFreeSpaceExW(std::nullptr_t, PULARGE_INTEGER avail, PULARGE_INTEGER total, PULARGE_INTEGER free_b) noexcept {
    return GetDiskFreeSpaceExA(nullptr, avail, total, free_b);
}

inline BOOL GetDiskFreeSpaceA(LPCSTR root, LPDWORD spc, LPDWORD bps, LPDWORD free_c, LPDWORD total_c) noexcept {
    struct statvfs vfs {};
    const std::string p = root ? win32_compat_fs_detail::norm_utf8(root) : ".";
    if (::statvfs(p.c_str(), &vfs) != 0) {
        SetLastError(win32_compat_fs_detail::errno_to_win32(errno));
        return FALSE;
    }
    const DWORD bsize = static_cast<DWORD>(vfs.f_frsize ? vfs.f_frsize : vfs.f_bsize);
    if (spc) *spc = 1;
    if (bps) *bps = bsize ? bsize : 4096;
    if (free_c) *free_c = static_cast<DWORD>(vfs.f_bavail > 0xFFFFFFFFULL ? 0xFFFFFFFFu : vfs.f_bavail);
    if (total_c) *total_c = static_cast<DWORD>(vfs.f_blocks > 0xFFFFFFFFULL ? 0xFFFFFFFFu : vfs.f_blocks);
    return TRUE;
}
inline BOOL GetDiskFreeSpaceW(LPCWSTR root, LPDWORD spc, LPDWORD bps, LPDWORD free_c, LPDWORD total_c) noexcept {
    if (!root) return GetDiskFreeSpaceA(nullptr, spc, bps, free_c, total_c);
    return GetDiskFreeSpaceA(win32_compat_fs_detail::norm_utf8_w(root).c_str(), spc, bps, free_c, total_c);
}
inline BOOL GetDiskFreeSpaceW(LPCSTR root, LPDWORD spc, LPDWORD bps, LPDWORD free_c, LPDWORD total_c) noexcept {
    return GetDiskFreeSpaceA(root, spc, bps, free_c, total_c);
}
inline BOOL GetDiskFreeSpaceW(std::nullptr_t, LPDWORD spc, LPDWORD bps, LPDWORD free_c, LPDWORD total_c) noexcept {
    return GetDiskFreeSpaceA(nullptr, spc, bps, free_c, total_c);
}

#endif  // _WIN32
