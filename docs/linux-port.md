# Leonida / Mandy — Linux Port Progress (`linux-port`)

This branch incrementally ports the Windows-only shims in `runtime/shims/` to Linux/POSIX without breaking `_WIN32` builds, building on top of Leonida's existing native Linux Vulkan/SPIR-V pipeline (`runtime/shims/d3d12_vulkan_device.cpp` and `tools/spirv_*.py`).

> **License & Policy:** GPL-3.0-or-later (preserving all upstream Leonida and VIctory notices). This repository and CI contain **zero** game files, keys, or proprietary binaries — all Linux lab validation is 100% synthetic/homebrew.

## Verified Linux Baseline (Debian 13 / GCC 14.2 / Vulkan 1.4.305 `llvmpipe`)

- **Native CMake Linux build (`-DLEONIDA_BUILD_WINDOWS_RUNTIME=OFF`):** 333/333 targets built with 0 errors.
- **C++/Vulkan/SPIR-V synthetic test matrix (155 `*_test` binaries on `llvmpipe`):**
  - `140 PASS` (including `vk_command_replay_test`, `vk_null_descriptor_test`, `vk_shader_fma_test`, `spirv_stage_link_test`, `spirv_f16_halves_test`, `spirv_stores_test`, `gfx10_tiling_test`, `gfx10_descriptors_test`, `d3d12_state_map_test`, `vulkan13_features_test`, `vulkan_mesh_limits_test`, `root_signature_test`, `host_cpu_test`)
  - `8 CLI` harnesses (require explicit `.spv` arguments)
  - `6 SKIP (rc=77)` (hardware `sparseBinding` strict residency or external shader corpus)
  - `1 FAIL` on `llvmpipe` (`vk_texture_test`, texel offset limits)
- **Python synthetic SPIR-V / CPU / swizzle tests:** `87 passed, 12 skipped, 47 subtests passed` (`pytest tests/test_ab_cpu.py tests/test_ab_control_flow.py tests/test_amd_swizzle.py`).

## Ported Shims Scorecard (`26 / 30` Win32 shims + `7` already portable = `33 / 37` Linux-ready)

### Already Portable (0 `<windows.h>` dependencies)
- `d3d12_vulkan_device.cpp`, `d3d12_com.cpp`, `dxgi_com.cpp`, `d3d12_xs_pso_stream.cpp`, `d3d12_xs_rootsig.cpp`, `package_splash.cpp`, `xbox_present.cpp`

### Ported to Linux on `linux-port` (via `runtime/shims/win32_compat.h` + portable `startup_trace.h` + POSIX `gta6rt_xtaskqueue`)
- [x] `runtime/shims/bcrypt_rng.cpp` — backed by Linux `getrandom()` (`<sys/random.h>`)
- [x] `runtime/shims/console_identity.h` + `console_registry.{h,cpp}` — `ConsoleMode` (`0x64` Series X / `0x60` Series S)
- [x] `runtime/shims/appnotify.cpp` — PSM constrained notifications + WER console path normalization/traversal guard
- [x] `runtime/shims/lifecycle.{h,cpp}` — AppStateChangeNotification suspend callbacks + `fit_window_to_area`
- [x] `runtime/shims/registry.cpp` — real `rt::shims::Table`, `find()`, `owns_dll()`, `parse_unimplemented_policy()`, `classify_import()`
- [x] `runtime/shims/xg_xs.cpp` + `xg_xs_layout.h` — GFX10 texture swizzle/layout (`XGSuggestSwizzleMode`, `XGCreateTextureComputer`)
- [x] `runtime/shims/winhttp_offline.cpp` — offline WinHTTP handle tree + `ERROR_WINHTTP_CANNOT_CONNECT`
- [x] `runtime/shims/acphal.cpp` — Audio Control Processor HAL & `mmap`-backed APU heap (`acphal_test`: **196 checks, 0 failures**)
- [x] `runtime/shims/xapu_queue.cpp` + `xapu_chad.cpp` — Xbox Series APU Opus packet/result queue & DSP queue (`xapu_chad_test`: **70 checks, 0 failures**)
- [x] `runtime/shims/xapu.cpp` + `chad.cpp` — legacy boot-stack APU/DSP shims (`xapu_test`: **18 checks, 0 failures**; `chad_test`: **12 checks, 0 failures**)
- [x] `runtime/shims/gameinput_no_sdl.cpp` + `gameinput_abi.h` — GameInput v0 COM ABI & scripted Xbox One pad with POSIX Event/Dispatcher/Threads (`gameinput_no_sdl_test` + `--input-script`: **66 checks, 0 failures**)
- [x] `runtime/shims/library_loader.cpp` — `LoadLibrary*` / `GetModuleHandle*` / `GetProcAddress` / `FreeLibrary` pseudo-handle shim routing (`xgameruntime_test` run-time load & late `atexit` teardown)
- [x] `runtime/shims/xgameruntime.cpp` + `shims/xtaskqueue/{ThreadPool,WaitTimer}_posix.cpp` — offline Xbox Game Runtime, `XTaskQueue`/`XAsync` POSIX backend, `XPackage`, `XSystem`, `XPersistentLocalStorage` (`xgameruntime_test`: **189 checks, 0 failures**)
- [x] `runtime/shims/xgameruntime_user.cpp` — offline signed-in `XUserImpl` & `LEONIDA_GAMERTAG` (`xgameruntime_user_test`: **46 checks, 0 failures**)
- [x] `runtime/shims/xgameruntime_store.cpp` — offline `XStoreImpl` game/package license (`xgameruntime_store_test`: **29 checks, 0 failures**)
- [x] `runtime/shims/xgameruntime_offline.cpp` — `XGameEvent`, `XGameUi`, `XGameStreaming`, `XDisplay` (`LEONIDA_HDR`), `XUserDevice`, `XAccessibility`, `XLauncher` (`xgameruntime_offline_test`: **77 checks, 0 failures**)
- [x] `runtime/shims/xgameruntime_gamesave.cpp` — atomic local `XGameSaveImpl` containers, blobs, backups & rollback with XDG save path fallback (`xgameruntime_gamesave_test`: **96 checks, 0 failures**)
- [x] `runtime/shims/process.cpp` — POSIX `pthread`-backed threads, `sched_setaffinity`/`pthread_setaffinity_np`, `WaitForMultipleObjects`, `FindFirstFile*`, `CommandLineToArgvW`, env/temp helpers (`process_cmdline_test`: **PASS**)
- [x] `runtime/shims/com_shim.cpp` — POSIX `pthread_key_t` TLS slots + per-thread COM apartment tracking (`com_shim_test`: **44 checks, 0 failures**)
- [x] `runtime/shims/silent_audio.cpp` — in-process WASAPI `IMMDeviceEnumerator`/`IAudioClient3`/`ISpatialAudioClient2` silent endpoint via `win32_compat_com.h` (`silent_audio_test`: **135 checks, 0 failures**)
- [x] `runtime/shims/ws2_offline.cpp` — loopback-only Winsock2 / `wsock32` shim over POSIX sockets with `win32_compat_ws2.h`, wildcard-to-loopback rewrite, multicast refusal, IOCP/APC overlapped completion (`ws2_offline_test`: **87 checks, 0 failures**)
- [x] `runtime/shims/file_system.cpp` — full `GAME:\`/`G:\`/`T:\` VFS with overlay copy-up, tombstones, case-insensitive ASCII+Latin-1 POSIX resolution, trailing-dot/space & wildcard parity, `win32_compat_fs.h`, `dladdr()` caller trace (`file_system_test`: **538 checks, 0 failures**)
- [x] `runtime/shims/dstorage.cpp` — Xbox DirectStorage queues, RFC 1950 zlib, BCPack BC1–BC7, macro-unshuffle swizzles, `sigsetjmp`/`SIGSEGV` guard (`title_page_watch.h`), `pread()` positional reads, `memfd_create`+`mmap(MAP_SHARED)` 64 KiB physical pages via `xmem_linux_subset.cpp` (`dstorage_test`: **555 checks, 0 failures**)
- [x] `runtime/shims/xbox_bvh_builder.cpp` + `xbox_bvh_builder_rules.h` — all 7 `XboxBvhBuilder.dll` exports over `win32_compat_d3d12_rt.h`, weak `d3d12_xs_device` proxy-unwrap hooks (auto-overridden when `d3d12_xs_device.cpp` links), postbuild `0x10` skip & 16-entry cap, disjoint 256 B rehydrate scratch regions (`xbox_bvh_builder_rules_test`: **20/20 PASS**; `xbox_bvh_builder_linux_test` + `--console`: **25 checks, 0 failures**)

### Remaining Backlog (`4` Win32 shims)
1. **Optional SDL3 Input (`gameinput.cpp`)** *(non-SDL `gameinput_no_sdl.cpp` already passes)*
2. **Core OS / Memory / GPU Bridge (`xmem.cpp`, `d3d12_xs.cpp`, `d3d12_xs_device.cpp`)**

## Quick Local Run (Linux)

```bash
cmake -S runtime -B build-linux -G Ninja -DCMAKE_BUILD_TYPE=Release -DLEONIDA_BUILD_WINDOWS_RUNTIME=OFF
cmake --build build-linux --target root_signature_test host_cpu_test linux_shims_block1_test linux_shims_block2_test acphal_test xapu_chad_test xapu_test chad_test gameinput_no_sdl_test xgameruntime_test xgameruntime_user_test xgameruntime_store_test xgameruntime_offline_test xgameruntime_gamesave_test process_cmdline_test com_shim_test silent_audio_test ws2_offline_test file_system_test dstorage_test xbox_bvh_builder_rules_test xbox_bvh_builder_linux_test
./build-linux/root_signature_test
./build-linux/host_cpu_test
./build-linux/linux_shims_block1_test
./build-linux/linux_shims_block2_test
./build-linux/acphal_test
./build-linux/xapu_chad_test
./build-linux/xapu_test
./build-linux/chad_test
./build-linux/gameinput_no_sdl_test
LEONIDA_INPUT_SCRIPT="0.5:a:0.2" ./build-linux/gameinput_no_sdl_test --input-script
./build-linux/xgameruntime_test
./build-linux/xgameruntime_user_test
LEONIDA_GAMERTAG=Tester42 ./build-linux/xgameruntime_user_test --expect-gamertag Tester42
./build-linux/xgameruntime_store_test
./build-linux/xgameruntime_offline_test
LEONIDA_HDR=1 ./build-linux/xgameruntime_offline_test
./build-linux/xgameruntime_gamesave_test
./build-linux/process_cmdline_test
./build-linux/com_shim_test
./build-linux/silent_audio_test
./build-linux/ws2_offline_test
./build-linux/file_system_test
./build-linux/dstorage_test
./build-linux/xbox_bvh_builder_rules_test
./build-linux/xbox_bvh_builder_linux_test
LEONIDA_BVH_BUILDER=console ./build-linux/xbox_bvh_builder_linux_test --console
```
