// Synthetic Linux unit test for Block 1 ported shims:
//   - bcrypt_rng (BCryptOpenAlgorithmProvider / BCryptGenRandom via Linux getrandom / BCryptCloseAlgorithmProvider)
//   - console_registry (RegOpenKeyW / RegOpenKeyExW / RegQueryValueExW / RegCloseKey -> ConsoleMode)
//   - appnotify (RegisterAppConstrainedChangeNotification / Unregister / WerRegisterFile / WerUnregisterFile)
//   - lifecycle (RegisterAppStateChangeNotification / Unregister / suspend callbacks / fit_window_to_area)
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>

#include "shims/console_registry.h"
#include "shims/lifecycle.h"
#include "shims/shims.h"
#include "shims/win32_compat.h"

namespace rt::shims {
namespace {
std::map<std::string, void*>& test_table() {
    static std::map<std::string, void*> t;
    return t;
}
}  // namespace

Table::Table(const Entry* entries, size_t count) {
    for (size_t i = 0; i < count; ++i) {
        test_table()[std::string(entries[i].dll) + "!" + entries[i].name] = entries[i].fn;
    }
}

void* find(const std::string& dll_lower, const std::string& name) {
    auto it = test_table().find(dll_lower + "!" + name);
    return it == test_table().end() ? nullptr : it->second;
}
}  // namespace rt::shims

namespace {
int g_suspend_hits = 0;
void WINAPI on_suspend(BOOLEAN quiesced, PVOID ctx) {
    if (quiesced == TRUE && ctx == reinterpret_cast<void*>(0x1234)) ++g_suspend_hits;
}
void WINAPI on_constrained(BOOLEAN, PVOID) {}
}  // namespace

int main() {
    // 1. bcrypt.dll
    using OpenAlgFn = NTSTATUS(WINAPI*)(BCRYPT_ALG_HANDLE*, LPCWSTR, LPCWSTR, ULONG);
    using GenRandomFn = NTSTATUS(WINAPI*)(BCRYPT_ALG_HANDLE, PUCHAR, ULONG, ULONG);
    using CloseAlgFn = NTSTATUS(WINAPI*)(BCRYPT_ALG_HANDLE, ULONG);

    auto open_alg = reinterpret_cast<OpenAlgFn>(rt::shims::find("bcrypt.dll", "BCryptOpenAlgorithmProvider"));
    auto gen_rng = reinterpret_cast<GenRandomFn>(rt::shims::find("bcrypt.dll", "BCryptGenRandom"));
    auto close_alg = reinterpret_cast<CloseAlgFn>(rt::shims::find("bcrypt.dll", "BCryptCloseAlgorithmProvider"));
    assert(open_alg && gen_rng && close_alg);

    unsigned char buf1[32]{}, buf2[32]{};
    assert(gen_rng(nullptr, buf1, sizeof(buf1), BCRYPT_USE_SYSTEM_PREFERRED_RNG) == 0);
    assert(gen_rng(nullptr, buf2, sizeof(buf2), BCRYPT_USE_SYSTEM_PREFERRED_RNG) == 0);
    assert(std::memcmp(buf1, buf2, sizeof(buf1)) != 0);

    BCRYPT_ALG_HANDLE h = nullptr;
    assert(open_alg(&h, L"RNG", nullptr, 0) == 0 && h != nullptr);
    unsigned char buf3[16]{};
    assert(gen_rng(h, buf3, sizeof(buf3), 0) == 0);
    assert(close_alg(h, 0) == 0);
    assert(close_alg(h, 0) == static_cast<NTSTATUS>(0xC0000008L));
    std::printf("PASS bcrypt_rng (getrandom + handle lifecycle + double-close guard)\n");

    // 2. console_registry
    unsetenv("LEONIDA_DEVICE_TYPE");
    HKEY oem = nullptr;
    assert(rt::shims::console_registry::reg_open_key_ex_w(
               HKEY_LOCAL_MACHINE, L"Software\\Microsoft\\Windows NT\\CurrentVersion\\OEM", 0, 0, &oem) ==
           ERROR_SUCCESS);
    DWORD type = 0, mode = 0, sz = sizeof(mode);
    assert(rt::shims::console_registry::reg_query_value_ex_w(
               oem, L"ConsoleMode", nullptr, &type, reinterpret_cast<LPBYTE>(&mode), &sz) == ERROR_SUCCESS);
    assert(type == REG_DWORD && mode == 0x64u);
    assert(rt::shims::console_registry::reg_close_key(oem) == ERROR_SUCCESS);

    setenv("LEONIDA_DEVICE_TYPE", "6", 1);
    oem = nullptr;
    assert(rt::shims::console_registry::reg_open_key_w(
               HKEY_LOCAL_MACHINE, L"software\\microsoft\\windows nt\\currentversion\\oem", &oem) == ERROR_SUCCESS);
    sz = sizeof(mode);
    assert(rt::shims::console_registry::reg_query_value_ex_w(
               oem, L"consolemode", nullptr, &type, reinterpret_cast<LPBYTE>(&mode), &sz) == ERROR_SUCCESS);
    assert(mode == 0x60u);
    assert(rt::shims::console_registry::reg_close_key(oem) == ERROR_SUCCESS);
    std::printf("PASS console_registry (Series X 0x64 & Series S 0x60)\n");

    // 3. appnotify (PSM constrained + WER path normalization & traversal guard)
    using RegConstrainedFn = DWORD(WINAPI*)(void(WINAPI*)(BOOLEAN, PVOID), PVOID, PVOID*);
    using UnregConstrainedFn = void(WINAPI*)(PVOID);
    using WerRegFn = HRESULT(WINAPI*)(PCWSTR, int, DWORD);
    using WerUnregFn = HRESULT(WINAPI*)(PCWSTR);

    auto reg_c = reinterpret_cast<RegConstrainedFn>(
        rt::shims::find("api-ms-win-core-psm-appnotify-l1-1-0.dll", "RegisterAppConstrainedChangeNotification"));
    auto unreg_c = reinterpret_cast<UnregConstrainedFn>(
        rt::shims::find("api-ms-win-core-psm-appnotify-l1-1-0.dll", "UnregisterAppConstrainedChangeNotification"));
    auto wer_reg = reinterpret_cast<WerRegFn>(
        rt::shims::find("api-ms-win-core-windowserrorreporting-l1-1-0.dll", "WerRegisterFile"));
    auto wer_unreg = reinterpret_cast<WerUnregFn>(
        rt::shims::find("api-ms-win-core-windowserrorreporting-l1-1-0.dll", "WerUnregisterFile"));
    assert(reg_c && unreg_c && wer_reg && wer_unreg);

    PVOID c_reg = nullptr;
    assert(reg_c(&on_constrained, nullptr, &c_reg) == ERROR_SUCCESS && c_reg != nullptr);
    unreg_c(c_reg);
    unreg_c(c_reg);  // safe double-unregister

    assert(wer_reg(L"GAME:\\logs\\crash.log", 2, 0x1) == S_OK);
    assert(wer_reg(L"GAME:\\..\\..\\escape.log", 2, 0x1) == HRESULT_FROM_WIN32(ERROR_INVALID_NAME));
    assert(wer_unreg(L"game:/logs/crash.log") == S_OK);
    std::printf("PASS appnotify (constrained notify + WER console path normalization & guard)\n");

    // 4. lifecycle (AppStateChangeNotification + fit_window_to_area)
    using RegStateFn = ULONG(WINAPI*)(void(WINAPI*)(BOOLEAN, PVOID), PVOID, PVOID*);
    using UnregStateFn = void(WINAPI*)(PVOID);
    auto reg_s = reinterpret_cast<RegStateFn>(
        rt::shims::find("api-ms-win-core-psm-appnotify-l1-1-0.dll", "RegisterAppStateChangeNotification"));
    auto unreg_s = reinterpret_cast<UnregStateFn>(
        rt::shims::find("api-ms-win-core-psm-appnotify-l1-1-0.dll", "UnregisterAppStateChangeNotification"));
    assert(reg_s && unreg_s);

    PVOID s_reg = nullptr;
    assert(reg_s(&on_suspend, reinterpret_cast<void*>(0x1234), &s_reg) == ERROR_SUCCESS && s_reg != nullptr);
    assert(rt::lifecycle::registered_notification_count() == 1);
    rt::lifecycle::invoke_suspend_callbacks_for_test();
    assert(g_suspend_hits == 1);
    unreg_s(s_reg);
    assert(rt::lifecycle::registered_notification_count() == 0);

    const RECT hd{0, 0, 1920, 1080};
    const auto [fw, fh] = rt::lifecycle::fit_window_to_area(hd, 3840, 2160);
    assert(fw == 1920 && fh == 1080);
    std::printf("PASS lifecycle (suspend callbacks + 4K->1080p window fit)\n");

    std::printf("linux_shims_block1_test: ALL 4 SHIMS PASSED\n");
    return 0;
}
