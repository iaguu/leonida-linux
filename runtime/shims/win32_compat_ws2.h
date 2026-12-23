// Minimal Winsock2 / MSWSock compatibility layer for Linux/POSIX.
// Included only when !_WIN32 by ws2_offline.cpp and ws2_offline_test.cpp.
// Zero overhead and zero changes on _WIN32 builds.
#pragma once

#ifndef _WIN32

#include "win32_compat.h"

#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/uio.h>
#include <unistd.h>

#include <cerrno>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#ifndef WSAAPI
#define WSAAPI
#endif
#ifndef PASCAL
#define PASCAL
#endif
#ifndef MAKEWORD
#define MAKEWORD(a, b) \
    static_cast<WORD>((static_cast<WORD>(static_cast<uint8_t>(a))) | (static_cast<WORD>(static_cast<uint8_t>(b)) << 8))
#endif

// ---- Basic Winsock scalar types ---------------------------------------------------------------------------------

using INT = int;
using u_int = unsigned int;
using SOCKET = uintptr_t;
using ADDRESS_FAMILY = sa_family_t;
using LPSOCKADDR = sockaddr*;
using PSOCKADDR = sockaddr*;
using PCSTR = const char*;
using PCHAR = char*;
using PWCHAR = wchar_t*;
using PWSTR = wchar_t*;
using LPGUID = GUID*;
using LPHANDLE = HANDLE*;
using ULONG_PTR = uintptr_t;

inline constexpr SOCKET INVALID_SOCKET = static_cast<SOCKET>(~uintptr_t{0});
inline constexpr int SOCKET_ERROR = -1;

// ---- Winsock error codes (standard Windows numbers) -------------------------------------------------------------

inline constexpr int WSAEINTR = 10004;
inline constexpr int WSAEFAULT = 10014;
inline constexpr int WSAEINVAL = 10022;
inline constexpr int WSAEADDRNOTAVAIL = 10049;
inline constexpr int WSAENETDOWN = 10050;
inline constexpr int WSAENETUNREACH = 10051;
inline constexpr int WSASERVICE_NOT_FOUND = 10108;
inline constexpr int WSAHOST_NOT_FOUND = 11001;
inline constexpr int WSA_IO_PENDING = 997;
inline constexpr int WSA_NOT_ENOUGH_MEMORY = 8;
inline constexpr DWORD WSA_WAIT_EVENT_0 = 0;
inline constexpr DWORD WSA_FLAG_OVERLAPPED = 0x01u;
inline constexpr DWORD JL_BOTH = 0x04u;
inline constexpr size_t MAXGETHOSTSTRUCT = 1024;

inline constexpr DWORD SIO_GET_EXTENSION_FUNCTION_POINTER = 0xC8000006u;
inline constexpr DWORD SIO_GET_MULTIPLE_EXTENSION_FUNCTION_POINTER = 0xC8000024u;

#define WSAID_CONNECTEX \
    {0x25a207b9, 0xddf3, 0x4660, {0x8e, 0xe9, 0x76, 0xe5, 0x8c, 0x74, 0x06, 0x3e}}
#define WSAID_WSASENDMSG \
    {0xa441e712, 0x754f, 0x43ca, {0x84, 0xa7, 0x0d, 0xee, 0x44, 0xcf, 0x60, 0x6d}}

// ---- Winsock structs --------------------------------------------------------------------------------------------

struct WSADATA {
    WORD wVersion;
    WORD wHighVersion;
    char szDescription[257];
    char szSystemStatus[129];
    unsigned short iMaxSockets;
    unsigned short iMaxUdpDg;
    char* lpVendorInfo;
};
using LPWSADATA = WSADATA*;

struct WSABUF {
    ULONG len;
    char* buf;
};
using LPWSABUF = WSABUF*;

struct QOS {
    int unused;
};
using LPQOS = QOS*;

struct SOCKET_ADDRESS {
    LPSOCKADDR lpSockaddr;
    INT iSockaddrLength;
};

struct SOCKET_ADDRESS_LIST {
    INT iAddressCount;
    SOCKET_ADDRESS Address[1];
};
using PSOCKET_ADDRESS_LIST = SOCKET_ADDRESS_LIST*;

using WSAOVERLAPPED = OVERLAPPED;
using LPWSAOVERLAPPED = OVERLAPPED*;
using LPWSAOVERLAPPED_COMPLETION_ROUTINE = void(CALLBACK*)(DWORD, DWORD, LPWSAOVERLAPPED, DWORD);

struct WSAMSG {
    LPSOCKADDR name;
    INT namelen;
    LPWSABUF lpBuffers;
    DWORD dwBufferCount;
    WSABUF Control;
    DWORD dwFlags;
};
using LPWSAMSG = WSAMSG*;

using ADDRINFOA = struct addrinfo;
using PADDRINFOA = ADDRINFOA*;

struct ADDRINFOW {
    int ai_flags;
    int ai_family;
    int ai_socktype;
    int ai_protocol;
    size_t ai_addrlen;
    PWSTR ai_canonname;
    sockaddr* ai_addr;
    ADDRINFOW* ai_next;
};
using PADDRINFOW = ADDRINFOW*;

struct ADDRINFOEXA {
    int ai_flags;
    int ai_family;
    int ai_socktype;
    int ai_protocol;
    size_t ai_addrlen;
    PCSTR ai_canonname;
    sockaddr* ai_addr;
    void* ai_blob;
    size_t ai_bloblen;
    LPGUID ai_provider;
    ADDRINFOEXA* ai_next;
};
using PADDRINFOEXA = ADDRINFOEXA*;

struct ADDRINFOEXW {
    int ai_flags;
    int ai_family;
    int ai_socktype;
    int ai_protocol;
    size_t ai_addrlen;
    PWSTR ai_canonname;
    sockaddr* ai_addr;
    void* ai_blob;
    size_t ai_bloblen;
    LPGUID ai_provider;
    ADDRINFOEXW* ai_next;
};
using PADDRINFOEXW = ADDRINFOEXW*;

using LPLOOKUPSERVICE_COMPLETION_ROUTINE = void(CALLBACK*)(DWORD, DWORD, LPWSAOVERLAPPED);

struct WSAQUERYSETA {
    DWORD dwSize;
    LPSTR lpszServiceInstanceName;
};
using LPWSAQUERYSETA = WSAQUERYSETA*;

struct WSAQUERYSETW {
    DWORD dwSize;
    LPWSTR lpszServiceInstanceName;
};
using LPWSAQUERYSETW = WSAQUERYSETW*;

using LPFN_CONNECTEX = BOOL(PASCAL*)(SOCKET, const sockaddr*, int, PVOID, DWORD, LPDWORD, LPOVERLAPPED);
using LPFN_WSASENDMSG = int(PASCAL*)(SOCKET, LPWSAMSG, DWORD, LPDWORD, LPWSAOVERLAPPED,
                                     LPWSAOVERLAPPED_COMPLETION_ROUTINE);

// ---- Error / socket / IOCP / APC state --------------------------------------------------------------------------

namespace win32_compat_ws2_detail {

inline int& last_error_slot() noexcept {
    static thread_local int err = 0;
    return err;
}

struct ApcEntry {
    LPWSAOVERLAPPED_COMPLETION_ROUTINE fn = nullptr;
    DWORD error = 0;
    DWORD bytes = 0;
    LPWSAOVERLAPPED ov = nullptr;
};

inline std::deque<ApcEntry>& apc_queue() {
    static thread_local std::deque<ApcEntry> q;
    return q;
}

struct IocpPacket {
    DWORD bytes = 0;
    ULONG_PTR key = 0;
    LPOVERLAPPED ov = nullptr;
};

struct IocpQueue {
    std::mutex mu;
    std::condition_variable cv;
    std::deque<IocpPacket> packets;
};

struct SocketBinding {
    IocpQueue* port = nullptr;
    ULONG_PTR key = 0;
};

struct GlobalWs2State {
    std::mutex mu;
    std::unordered_map<HANDLE, IocpQueue*> ports;
    std::unordered_map<SOCKET, SocketBinding> socket_ports;
    std::unordered_map<SOCKET, bool> socket_overlapped;
};

inline GlobalWs2State& global_state() {
    static auto* s = new GlobalWs2State();
    return *s;
}

inline int errno_to_wsa(int e) noexcept {
    switch (e) {
        case 0: return 0;
        case EINTR: return WSAEINTR;
        case EFAULT: return WSAEFAULT;
        case EINVAL: return WSAEINVAL;
        case EADDRNOTAVAIL: return WSAEADDRNOTAVAIL;
        case ENETDOWN: return WSAENETDOWN;
        case ENETUNREACH: return WSAENETUNREACH;
        case ENOMEM: return WSA_NOT_ENOUGH_MEMORY;
        default: return e;
    }
}

inline std::string wide_to_utf8(const wchar_t* w) {
    if (!w) return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
    if (n <= 1) return {};
    std::string out(static_cast<size_t>(n - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w, -1, out.data(), n, nullptr, nullptr);
    return out;
}

inline wchar_t* dup_utf8_to_wide(const char* s) {
    if (!s) return nullptr;
    const int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, nullptr, 0);
    if (n <= 0) return nullptr;
    auto* out = static_cast<wchar_t*>(std::malloc(static_cast<size_t>(n) * sizeof(wchar_t)));
    if (out) MultiByteToWideChar(CP_UTF8, 0, s, -1, out, n);
    return out;
}

inline bool is_overlapped_socket(SOCKET s) {
    auto& st = global_state();
    std::lock_guard<std::mutex> lock(st.mu);
    auto it = st.socket_overlapped.find(s);
    return it == st.socket_overlapped.end() ? true : it->second;
}

inline void complete_sync_overlapped(SOCKET s, DWORD bytes, LPWSAOVERLAPPED ov,
                                     LPWSAOVERLAPPED_COMPLETION_ROUTINE routine) {
    if (!ov) return;
    if (!is_overlapped_socket(s)) return;
    ov->Internal = 0;
    ov->InternalHigh = 0;
    if (routine) {
        apc_queue().push_back({routine, 0, 0, ov});
        return;
    }
    if (ov->hEvent) {
        SetEvent(ov->hEvent);
        return;
    }
    IocpQueue* q = nullptr;
    ULONG_PTR key = 0;
    {
        auto& st = global_state();
        std::lock_guard<std::mutex> lock(st.mu);
        auto it = st.socket_ports.find(s);
        if (it != st.socket_ports.end()) {
            q = it->second.port;
            key = it->second.key;
        }
    }
    if (q) {
        std::lock_guard<std::mutex> lock(q->mu);
        q->packets.push_back({0, key, ov});
        q->cv.notify_one();
    }
    (void)bytes;
}

}  // namespace win32_compat_ws2_detail

inline void WSASetLastError(int err) noexcept { win32_compat_ws2_detail::last_error_slot() = err; }
inline int WSAGetLastError() noexcept { return win32_compat_ws2_detail::last_error_slot(); }

inline int WSAStartup(WORD version, LPWSADATA data) noexcept {
    if (data) {
        std::memset(data, 0, sizeof(*data));
        data->wVersion = version;
        data->wHighVersion = MAKEWORD(2, 2);
        std::strcpy(data->szDescription, "Leonida POSIX Winsock2 Compat");
        std::strcpy(data->szSystemStatus, "Running");
    }
    WSASetLastError(0);
    return 0;
}

inline int WSACleanup() noexcept { return 0; }

inline int closesocket(SOCKET s) noexcept {
    {
        auto& st = win32_compat_ws2_detail::global_state();
        std::lock_guard<std::mutex> lock(st.mu);
        st.socket_ports.erase(s);
        st.socket_overlapped.erase(s);
    }
    const int rc = ::close(static_cast<int>(s));
    if (rc != 0) WSASetLastError(win32_compat_ws2_detail::errno_to_wsa(errno));
    return rc;
}

inline int getsockname(SOCKET s, sockaddr* addr, int* len) noexcept {
    socklen_t sl = len ? static_cast<socklen_t>(*len) : 0;
    const int rc = ::getsockname(static_cast<int>(s), addr, len ? &sl : nullptr);
    if (len) *len = static_cast<int>(sl);
    if (rc != 0) WSASetLastError(win32_compat_ws2_detail::errno_to_wsa(errno));
    return rc;
}

inline int bind(SOCKET s, const sockaddr* addr, int len) noexcept {
    const int rc = ::bind(static_cast<int>(s), addr, static_cast<socklen_t>(len));
    if (rc != 0) WSASetLastError(win32_compat_ws2_detail::errno_to_wsa(errno));
    return rc;
}

inline int listen(SOCKET s, int backlog) noexcept {
    const int rc = ::listen(static_cast<int>(s), backlog);
    if (rc != 0) WSASetLastError(win32_compat_ws2_detail::errno_to_wsa(errno));
    return rc;
}

inline int recv(SOCKET s, void* buf, size_t len, int flags) noexcept {
    const ssize_t rc = ::recv(static_cast<int>(s), buf, len, flags);
    if (rc < 0) WSASetLastError(win32_compat_ws2_detail::errno_to_wsa(errno));
    return static_cast<int>(rc);
}

inline int sendto(SOCKET s, const void* buf, size_t len, int flags, const sockaddr* to, int tolen) noexcept {
    const ssize_t rc = ::sendto(static_cast<int>(s), buf, len, flags, to,
                                static_cast<socklen_t>(tolen > 0 ? tolen : 0));
    if (rc < 0) WSASetLastError(win32_compat_ws2_detail::errno_to_wsa(errno));
    return static_cast<int>(rc);
}

inline SOCKET WSASocketW(int af, int type, int proto, void*, DWORD, DWORD flags) noexcept {
    const int fd = ::socket(af, type, proto);
    if (fd < 0) {
        WSASetLastError(win32_compat_ws2_detail::errno_to_wsa(errno));
        return INVALID_SOCKET;
    }
    const SOCKET s = static_cast<SOCKET>(fd);
    auto& st = win32_compat_ws2_detail::global_state();
    std::lock_guard<std::mutex> lock(st.mu);
    st.socket_overlapped[s] = (flags & WSA_FLAG_OVERLAPPED) != 0;
    return s;
}

inline HANDLE WSACreateEvent() noexcept { return CreateEventW(nullptr, TRUE, FALSE, nullptr); }
inline BOOL WSACloseEvent(HANDLE ev) noexcept { return CloseHandle(ev); }

inline DWORD WSAWaitForMultipleEvents(DWORD count, const HANDLE* events, BOOL wait_all, DWORD timeout_ms,
                                      BOOL) noexcept {
    return WaitForMultipleObjects(count, events, wait_all, timeout_ms);
}

inline BOOL WSAGetOverlappedResult(SOCKET, LPWSAOVERLAPPED ov, LPDWORD bytes, BOOL, LPDWORD flags) noexcept {
    if (!ov) {
        WSASetLastError(WSAEINVAL);
        return FALSE;
    }
    if (bytes) *bytes = static_cast<DWORD>(ov->InternalHigh);
    if (flags) *flags = 0;
    return ov->Internal == 0 ? TRUE : FALSE;
}

inline HANDLE CreateIoCompletionPort(HANDLE file_handle, HANDLE existing_port, ULONG_PTR key, DWORD) noexcept {
    auto& st = win32_compat_ws2_detail::global_state();
    std::lock_guard<std::mutex> lock(st.mu);
    HANDLE port = existing_port;
    win32_compat_ws2_detail::IocpQueue* q = nullptr;
    if (!port) {
        port = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        if (!port) return nullptr;
        q = new (std::nothrow) win32_compat_ws2_detail::IocpQueue();
        if (!q) {
            CloseHandle(port);
            return nullptr;
        }
        st.ports[port] = q;
    } else {
        auto it = st.ports.find(port);
        if (it == st.ports.end()) return nullptr;
        q = it->second;
    }
    if (file_handle != INVALID_HANDLE_VALUE) {
        st.socket_ports[reinterpret_cast<SOCKET>(file_handle)] = {q, key};
    }
    return port;
}

inline BOOL GetQueuedCompletionStatus(HANDLE port, LPDWORD bytes, ULONG_PTR* key, LPOVERLAPPED* ov,
                                      DWORD timeout_ms) noexcept {
    win32_compat_ws2_detail::IocpQueue* q = nullptr;
    {
        auto& st = win32_compat_ws2_detail::global_state();
        std::lock_guard<std::mutex> lock(st.mu);
        auto it = st.ports.find(port);
        if (it == st.ports.end()) return FALSE;
        q = it->second;
    }
    std::unique_lock<std::mutex> lock(q->mu);
    if (q->packets.empty()) {
        if (timeout_ms == INFINITE) {
            q->cv.wait(lock, [&] { return !q->packets.empty(); });
        } else {
            q->cv.wait_for(lock, std::chrono::milliseconds(timeout_ms), [&] { return !q->packets.empty(); });
        }
    }
    if (q->packets.empty()) {
        if (ov) *ov = nullptr;
        WSASetLastError(WAIT_TIMEOUT);
        return FALSE;
    }
    const auto pkt = q->packets.front();
    q->packets.pop_front();
    if (bytes) *bytes = pkt.bytes;
    if (key) *key = pkt.key;
    if (ov) *ov = pkt.ov;
    return TRUE;
}

inline DWORD SleepEx(DWORD ms, BOOL alertable) noexcept {
    if (ms > 0) std::this_thread::sleep_for(std::chrono::milliseconds(ms));
    if (alertable) {
        auto& q = win32_compat_ws2_detail::apc_queue();
        if (!q.empty()) {
            while (!q.empty()) {
                auto entry = q.front();
                q.pop_front();
                if (entry.fn) entry.fn(entry.error, entry.bytes, entry.ov, 0);
            }
            return 0x000000C0u;  // WAIT_IO_COMPLETION
        }
    }
    return 0;
}

inline void FreeAddrInfoW(PADDRINFOW head) noexcept {
    while (head) {
        PADDRINFOW next = head->ai_next;
        std::free(head->ai_canonname);
        std::free(head->ai_addr);
        std::free(head);
        head = next;
    }
}

inline INT linux_get_addr_info_w(const wchar_t* node, const wchar_t* service, const ADDRINFOW* hints,
                                 PADDRINFOW* result) noexcept {
    if (!result) return WSAEINVAL;
    *result = nullptr;
    const bool has_node = (node != nullptr);
    const bool has_service = (service != nullptr);
    const std::string n = has_node ? win32_compat_ws2_detail::wide_to_utf8(node) : std::string();
    const std::string s = has_service ? win32_compat_ws2_detail::wide_to_utf8(service) : std::string();
    ADDRINFOA ha{};
    const ADDRINFOA* hp = nullptr;
    if (hints) {
        ha.ai_flags = hints->ai_flags;
        ha.ai_family = hints->ai_family;
        ha.ai_socktype = hints->ai_socktype;
        ha.ai_protocol = hints->ai_protocol;
        hp = &ha;
    }
    PADDRINFOA res = nullptr;
    const int rc = ::getaddrinfo(has_node ? n.c_str() : nullptr, has_service ? s.c_str() : nullptr, hp, &res);
    if (rc != 0) return rc;
    PADDRINFOW head = nullptr;
    PADDRINFOW* tail = &head;
    for (PADDRINFOA cur = res; cur; cur = cur->ai_next) {
        auto* out = static_cast<PADDRINFOW>(std::calloc(1, sizeof(ADDRINFOW)));
        if (!out) {
            FreeAddrInfoW(head);
            ::freeaddrinfo(res);
            return WSA_NOT_ENOUGH_MEMORY;
        }
        out->ai_flags = cur->ai_flags;
        out->ai_family = cur->ai_family;
        out->ai_socktype = cur->ai_socktype;
        out->ai_protocol = cur->ai_protocol;
        out->ai_addrlen = cur->ai_addrlen;
        if (cur->ai_addr && cur->ai_addrlen > 0) {
            out->ai_addr = static_cast<sockaddr*>(std::malloc(cur->ai_addrlen));
            if (out->ai_addr) std::memcpy(out->ai_addr, cur->ai_addr, cur->ai_addrlen);
        }
        out->ai_canonname = win32_compat_ws2_detail::dup_utf8_to_wide(cur->ai_canonname);
        *tail = out;
        tail = &out->ai_next;
    }
    ::freeaddrinfo(res);
    *result = head;
    return 0;
}

inline int linux_send_buffers(SOCKET s, LPWSABUF buffers, DWORD count, LPDWORD bytes_sent, int flags,
                              const sockaddr* to, int tolen) noexcept {
    std::vector<iovec> iov;
    iov.reserve(count);
    for (DWORD i = 0; i < count; ++i) {
        iovec v{};
        v.iov_base = buffers[i].buf;
        v.iov_len = buffers[i].len;
        iov.push_back(v);
    }
    msghdr mh{};
    mh.msg_name = const_cast<sockaddr*>(to);
    mh.msg_namelen = static_cast<socklen_t>(tolen > 0 ? tolen : 0);
    mh.msg_iov = iov.data();
    mh.msg_iovlen = iov.size();
    const ssize_t n = ::sendmsg(static_cast<int>(s), &mh, flags);
    if (n < 0) {
        WSASetLastError(win32_compat_ws2_detail::errno_to_wsa(errno));
        return SOCKET_ERROR;
    }
    if (bytes_sent) *bytes_sent = static_cast<DWORD>(n);
    return 0;
}

#endif  // _WIN32
