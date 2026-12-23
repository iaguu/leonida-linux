// Real Linux memfd_create + mmap(MAP_SHARED) subset of xmem.cpp (64 KiB physical pages & multi-VA aliasing).
// Used by dstorage_test on Linux until full xmem.cpp is ported in Block 7.
// Zero impact on _WIN32 builds.
#ifndef _WIN32

#include "win32_compat_dstorage.h"
#include "shims.h"
#include "xmem.h"
#include "../src/title_page_watch.h"

#include <sys/mman.h>
#include <sys/syscall.h>
#include <unistd.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <map>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace rt::xmem {
namespace {

constexpr size_t kPhysPage = 0x10000;  // 64 KiB Xbox physical page

struct BackingPool {
    int fd = -1;
    uint64_t next_offset = 0;
    uint64_t capacity = 0;
    std::vector<uint64_t> free_pages;
};

struct PhysPage {
    int fd = -1;
    uint64_t offset = 0;
    uint8_t* scratch = nullptr;  // dedicated writable RW alias for transfer_physical
    std::vector<uintptr_t> mappings;
};

struct Window {
    uintptr_t base = 0;
    size_t size = 0;
    DWORD protect = PAGE_READWRITE;
};

struct State {
    std::mutex mu;
    BackingPool pool;
    uint64_t next_page_id = 1;
    std::unordered_map<uint64_t, PhysPage> pages;
    std::map<uintptr_t, Window> windows;
    std::unordered_map<uintptr_t, uint64_t> va_to_page;  // 64 KiB-aligned VA -> page id
};

State& state() {
    static auto* s = new State();
    return *s;
}

bool ensure_pool_locked(State& st, size_t need_bytes) {
    if (st.pool.fd < 0) {
        const int fd = static_cast<int>(::syscall(SYS_memfd_create, "leonida_xmem_phys", MFD_CLOEXEC));
        if (fd < 0) return false;
        st.pool.fd = fd;
    }
    if (st.pool.next_offset + need_bytes > st.pool.capacity) {
        const uint64_t grow = std::max<uint64_t>(need_bytes, 64ull << 20);
        const uint64_t new_cap = st.pool.capacity + grow;
        if (::ftruncate(st.pool.fd, static_cast<off_t>(new_cap)) != 0) return false;
        st.pool.capacity = new_cap;
    }
    return true;
}

int win_prot_to_posix(DWORD prot) {
    switch (prot & 0xFFu) {
        case PAGE_NOACCESS: return PROT_NONE;
        case PAGE_READONLY: return PROT_READ;
        case PAGE_EXECUTE_READ: return PROT_READ | PROT_EXEC;
        case PAGE_EXECUTE_READWRITE: return PROT_READ | PROT_WRITE | PROT_EXEC;
        default: return PROT_READ | PROT_WRITE;
    }
}

void* WINAPI xmem_virtual_alloc(void* addr, size_t size, DWORD, uint64_t, DWORD protect) {
    if (size == 0) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return nullptr;
    }
    const size_t aligned = (size + kPhysPage - 1) & ~(kPhysPage - 1);
    const size_t over = aligned + kPhysPage;
    void* raw = ::mmap(addr, over, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (raw == MAP_FAILED) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return nullptr;
    }
    const uintptr_t raw_addr = reinterpret_cast<uintptr_t>(raw);
    const uintptr_t base = (raw_addr + kPhysPage - 1) & ~(kPhysPage - 1);
    if (base > raw_addr) ::munmap(raw, base - raw_addr);
    const size_t tail = (raw_addr + over) - (base + aligned);
    if (tail > 0) ::munmap(reinterpret_cast<void*>(base + aligned), tail);
    void* p = reinterpret_cast<void*>(base);
    // Keep track of the virtual window; physical mappings replace slices with MAP_SHARED | MAP_FIXED.
    State& st = state();
    std::lock_guard lock(st.mu);
    st.windows[base] = {base, aligned, protect};
    return p;
}

BOOL WINAPI xmem_allocate_physical_pages(uint64_t, uint64_t* count_ptr, uint64_t* out_pages) {
    if (!count_ptr || !out_pages || *count_ptr == 0) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    const size_t count = static_cast<size_t>(*count_ptr);
    State& st = state();
    std::lock_guard lock(st.mu);
    if (!ensure_pool_locked(st, count * kPhysPage)) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return FALSE;
    }
    for (size_t i = 0; i < count; ++i) {
        uint64_t off = 0;
        if (!st.pool.free_pages.empty()) {
            off = st.pool.free_pages.back();
            st.pool.free_pages.pop_back();
        } else {
            off = st.pool.next_offset;
            st.pool.next_offset += kPhysPage;
        }
        void* scratch = ::mmap(nullptr, kPhysPage, PROT_READ | PROT_WRITE, MAP_SHARED, st.pool.fd,
                               static_cast<off_t>(off));
        if (scratch == MAP_FAILED) {
            SetLastError(ERROR_NOT_ENOUGH_MEMORY);
            return FALSE;
        }
        std::memset(scratch, 0, kPhysPage);
        const uint64_t id = st.next_page_id++;
        st.pages[id] = {st.pool.fd, off, static_cast<uint8_t*>(scratch), {}};
        out_pages[i] = id;
    }
    return TRUE;
}

BOOL WINAPI xmem_free_physical_pages(uint64_t count, const uint64_t* page_array) {
    if (!page_array) return FALSE;
    State& st = state();
    std::lock_guard lock(st.mu);
    for (size_t i = 0; i < static_cast<size_t>(count); ++i) {
        auto it = st.pages.find(page_array[i]);
        if (it == st.pages.end()) continue;
        for (uintptr_t va : it->second.mappings) {
            ::mmap(reinterpret_cast<void*>(va), kPhysPage, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
            st.va_to_page.erase(va);
            leonida::title_page_aliases::set(va, false);
        }
        if (it->second.scratch) ::munmap(it->second.scratch, kPhysPage);
        st.pool.free_pages.push_back(it->second.offset);
        st.pages.erase(it);
    }
    return TRUE;
}

void* WINAPI xmem_map_physical_pages(void* base_addr, uint64_t count, const uint64_t* page_array) {
    const uintptr_t base = reinterpret_cast<uintptr_t>(base_addr);
    if (!base_addr || (base & (kPhysPage - 1)) != 0 || count == 0) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return nullptr;
    }
    State& st = state();
    std::lock_guard lock(st.mu);
    int pprot = PROT_READ | PROT_WRITE;
    for (const auto& [wb, w] : st.windows) {
        if (base >= wb && base < wb + w.size) {
            pprot = win_prot_to_posix(w.protect ? w.protect : PAGE_READWRITE);
            break;
        }
    }
    for (size_t i = 0; i < static_cast<size_t>(count); ++i) {
        const uintptr_t va = base + i * kPhysPage;
        // Unmap any prior page at `va`.
        if (auto old = st.va_to_page.find(va); old != st.va_to_page.end()) {
            if (auto pit = st.pages.find(old->second); pit != st.pages.end()) {
                auto& ms = pit->second.mappings;
                ms.erase(std::remove(ms.begin(), ms.end(), va), ms.end());
            }
            st.va_to_page.erase(old);
            leonida::title_page_aliases::set(va, false);
        }
        if (!page_array || page_array[i] == 0) {
            ::mmap(reinterpret_cast<void*>(va), kPhysPage, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
            continue;
        }
        auto pit = st.pages.find(page_array[i]);
        if (pit == st.pages.end()) {
            SetLastError(ERROR_INVALID_PARAMETER);
            return nullptr;
        }
        void* mapped = ::mmap(reinterpret_cast<void*>(va), kPhysPage, pprot, MAP_SHARED | MAP_FIXED, pit->second.fd,
                              static_cast<off_t>(pit->second.offset));
        if (mapped == MAP_FAILED) {
            SetLastError(ERROR_INVALID_ADDRESS);
            return nullptr;
        }
        pit->second.mappings.push_back(va);
        st.va_to_page[va] = page_array[i];
        if (pit->second.mappings.size() > 1) {
            for (uintptr_t mva : pit->second.mappings) leonida::title_page_aliases::set(mva, true);
        }
    }
    leonida::title_memory_map::changed(base_addr, static_cast<size_t>(count) * kPhysPage);
    return base_addr;
}

}  // namespace

bool commit_physical_range(const void*, std::size_t) { return true; }
bool commit_physical_pages(const std::uint64_t*, std::size_t) { return true; }

bool reopen_unowned(std::uintptr_t begin, std::uintptr_t end) {
    State& st = state();
    std::lock_guard lock(st.mu);
    bool reopened = false;
    for (uintptr_t va = begin & ~(kPhysPage - 1); va < end; va += kPhysPage) {
        if (st.va_to_page.find(va) == st.va_to_page.end()) continue;
        if (::mprotect(reinterpret_cast<void*>(va), kPhysPage, PROT_READ | PROT_WRITE) == 0) {
            reopened = true;
        }
    }
    return reopened;
}

bool transfer_physical(std::span<const std::uint64_t> pages, std::uint16_t offset, std::span<std::uint8_t> staging,
                       bool write) {
    if (staging.empty()) return true;
    State& st = state();
    std::lock_guard lock(st.mu);
    struct TargetPage {
        uint8_t* scratch = nullptr;
        std::vector<uintptr_t> mappings;
    };
    std::vector<TargetPage> targets;
    targets.reserve(pages.size());
    for (uint64_t id : pages) {
        auto it = st.pages.find(id);
        if (it == st.pages.end() || !it->second.scratch) {
            SetLastError(ERROR_INVALID_PARAMETER);
            return false;
        }
        targets.push_back({it->second.scratch, it->second.mappings});
    }
    size_t done = 0;
    size_t page_idx = 0;
    size_t page_off = offset;
    while (done < staging.size()) {
        if (page_idx >= targets.size()) {
            SetLastError(ERROR_INVALID_PARAMETER);
            return false;
        }
        const size_t chunk = std::min(kPhysPage - page_off, staging.size() - done);
        if (write) {
            std::memcpy(targets[page_idx].scratch + page_off, staging.data() + done, chunk);
            for (uintptr_t va : targets[page_idx].mappings) {
                leonida::title_texel_writes::note(reinterpret_cast<void*>(va + page_off), chunk);
            }
        } else {
            std::memcpy(staging.data() + done, targets[page_idx].scratch + page_off, chunk);
        }
        done += chunk;
        page_off = 0;
        ++page_idx;
    }
    return true;
}

}  // namespace rt::xmem

namespace {
using namespace rt::xmem;
}

SHIM_TABLE(xmem_linux_subset,
    {"xmem.dll", "XMemVirtualAlloc", reinterpret_cast<void*>(&xmem_virtual_alloc)},
    {"xmem.dll", "XMemAllocatePhysicalPages", reinterpret_cast<void*>(&xmem_allocate_physical_pages)},
    {"xmem.dll", "XMemFreePhysicalPages", reinterpret_cast<void*>(&xmem_free_physical_pages)},
    {"xmem.dll", "XMemMapPhysicalPages", reinterpret_cast<void*>(&xmem_map_physical_pages)},
);

#endif  // _WIN32
