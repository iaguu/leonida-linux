// Synthetic Linux unit test for Commit 2 ported shims:
//   - REAL registry.cpp (rt::shims::Table, find, owns_dll, parse_unimplemented_policy, classify_import)
//   - xg_xs.cpp (XGSuggestSwizzleMode + XGCreateTextureComputer)
//   - winhttp_offline.cpp (WinHttpOpen / Connect / OpenRequest / SendRequest offline refusal / CloseHandle)
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "shims/shims.h"
#include "shims/win32_compat.h"

namespace {
struct XgResourceDesc {
    uint32_t dimension;
    uint64_t alignment;
    uint64_t width;
    uint32_t height;
    uint16_t depth_or_array;
    uint16_t mips;
    uint32_t format;
    uint32_t sample_count;
    uint32_t sample_quality;
    uint32_t layout;
    uint32_t flags;
};
}  // namespace

int main() {
    // 1. REAL registry.cpp checks
    assert(rt::shims::parse_unimplemented_policy("fail") == rt::shims::UnimplementedPolicy::Fail);
    assert(rt::shims::parse_unimplemented_policy("stop") == rt::shims::UnimplementedPolicy::Stop);
    assert(rt::shims::parse_unimplemented_policy("log") == rt::shims::UnimplementedPolicy::Log);
    assert(rt::shims::classify_import("d3d12.dll", "D3D12CreateDevice") == rt::shims::ReturnClass::HResult);
    assert(rt::shims::owns_dll("xg_xs.dll"));
    assert(rt::shims::owns_dll("winhttp.dll"));
    assert(!rt::shims::owns_dll("kernel32.dll"));
    std::printf("PASS registry.cpp (real SHIM_TABLE + policy + owns_dll + classify_import)\n");

    // 2. xg_xs.dll: XGSuggestSwizzleMode + XGCreateTextureComputer
    using SuggestFn = HRESULT(WINAPI*)(const void*, uint32_t, uint32_t*);
    using CreateCompFn = HRESULT(WINAPI*)(const void*, void**);
    auto suggest = reinterpret_cast<SuggestFn>(rt::shims::find("xg_xs.dll", "XGSuggestSwizzleMode"));
    auto create_comp = reinterpret_cast<CreateCompFn>(rt::shims::find("xg_xs.dll", "XGCreateTextureComputer"));
    assert(suggest && create_comp);

    XgResourceDesc desc{};
    desc.dimension = 3;  // Texture2D
    desc.width = 256;
    desc.height = 256;
    desc.depth_or_array = 1;
    desc.mips = 1;
    desc.format = 28;  // DXGI_FORMAT_R8G8B8A8_UNORM
    desc.sample_count = 1;
    uint32_t swizzle_mode = 0;
    assert(suggest(&desc, 0, &swizzle_mode) == S_OK);
    assert((swizzle_mode & 0x100u) != 0);

    desc.layout = swizzle_mode;
    void* comp = nullptr;
    assert(create_comp(&desc, &comp) == S_OK && comp != nullptr);
    using ReleaseFn = uint32_t(WINAPI*)(void*);
    auto** vtbl = *reinterpret_cast<void***>(comp);
    auto release = reinterpret_cast<ReleaseFn>(vtbl[1]);
    assert(release(comp) == 0);
    std::printf("PASS xg_xs.dll (XGSuggestSwizzleMode=0x%x + XGCreateTextureComputer + Release)\n", swizzle_mode);

    // 3. winhttp_offline.dll: session -> connect -> request -> SendRequest fails offline -> close
    using OpenFn = HINTERNET(WINAPI*)(LPCWSTR, DWORD, LPCWSTR, LPCWSTR, DWORD);
    using ConnectFn = HINTERNET(WINAPI*)(HINTERNET, LPCWSTR, INTERNET_PORT, DWORD);
    using OpenReqFn = HINTERNET(WINAPI*)(HINTERNET, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR*, DWORD);
    using SendReqFn = BOOL(WINAPI*)(HINTERNET, LPCWSTR, DWORD, LPVOID, DWORD, DWORD, DWORD_PTR);
    using CloseFn = BOOL(WINAPI*)(HINTERNET);

    auto w_open = reinterpret_cast<OpenFn>(rt::shims::find("winhttp.dll", "WinHttpOpen"));
    auto w_conn = reinterpret_cast<ConnectFn>(rt::shims::find("winhttp.dll", "WinHttpConnect"));
    auto w_req = reinterpret_cast<OpenReqFn>(rt::shims::find("winhttp.dll", "WinHttpOpenRequest"));
    auto w_send = reinterpret_cast<SendReqFn>(rt::shims::find("winhttp.dll", "WinHttpSendRequest"));
    auto w_close = reinterpret_cast<CloseFn>(rt::shims::find("winhttp.dll", "WinHttpCloseHandle"));
    assert(w_open && w_conn && w_req && w_send && w_close);

    HINTERNET sess = w_open(L"LeonidaTest/1.0", 0, nullptr, nullptr, 0);
    assert(sess != nullptr);
    HINTERNET conn = w_conn(sess, L"example.invalid", 443, 0);
    assert(conn != nullptr);
    HINTERNET req = w_req(conn, L"GET", L"/telemetry", nullptr, nullptr, nullptr, 0);
    assert(req != nullptr);
    SetLastError(0);
    assert(w_send(req, nullptr, 0, nullptr, 0, 0, 0) == FALSE);
    assert(GetLastError() == ERROR_WINHTTP_CANNOT_CONNECT);
    assert(w_close(req) == TRUE);
    assert(w_close(conn) == TRUE);
    assert(w_close(sess) == TRUE);
    std::printf("PASS winhttp_offline.dll (handle tree + offline CANNOT_CONNECT refusal)\n");

    std::printf("linux_shims_block2_test: ALL PASSED\n");
    return 0;
}
