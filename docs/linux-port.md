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

## Ported Shims Scorecard (`7 / 30` Win32 shims + `7` already portable)

### Already Portable (0 `<windows.h>` dependencies)
- `d3d12_vulkan_device.cpp`, `d3d12_com.cpp`, `dxgi_com.cpp`, `d3d12_xs_pso_stream.cpp`, `d3d12_xs_rootsig.cpp`, `package_splash.cpp`, `xbox_present.cpp`

### Ported to Linux on `linux-port` (via `runtime/shims/win32_compat.h`)
- [x] `runtime/shims/bcrypt_rng.cpp` — backed by Linux `getrandom()` (`<sys/random.h>`)
- [x] `runtime/shims/console_identity.h` + `console_registry.{h,cpp}` — `ConsoleMode` (`0x64` Series X / `0x60` Series S)
- [x] `runtime/shims/appnotify.cpp` — PSM constrained notifications + WER console path normalization/traversal guard
- [x] `runtime/shims/lifecycle.{h,cpp}` — AppStateChangeNotification suspend callbacks + `fit_window_to_area`
- [x] `runtime/shims/registry.cpp` — real `rt::shims::Table`, `find()`, `owns_dll()`, `parse_unimplemented_policy()`, `classify_import()`
- [x] `runtime/shims/xg_xs.cpp` + `xg_xs_layout.h` — GFX10 texture swizzle/layout (`XGSuggestSwizzleMode`, `XGCreateTextureComputer`)
- [x] `runtime/shims/winhttp_offline.cpp` — offline WinHTTP handle tree + `ERROR_WINHTTP_CANNOT_CONNECT`

### Remaining Backlog
1. **Xbox Services Offline (`xgameruntime*.cpp`, 5 files)**
2. **VFS & DirectStorage (`file_system.cpp`, `dstorage.cpp`)**
3. **Audio & Input (`silent_audio.cpp`, `acphal.cpp`, `xapu*.cpp`, `chad.cpp`, `gameinput*.cpp`, `com_shim.cpp`)**
4. **Winsock2 Offline (`ws2_offline.cpp`)**
5. **Core OS / Memory / GPU Bridge (`xmem.cpp`, `d3d12_xs_device.cpp`, `process.cpp`, `library_loader.cpp`, `xbox_bvh_builder.cpp`)**

## Quick Local Run (Linux)

```bash
cmake -S runtime -B build-linux -G Ninja -DCMAKE_BUILD_TYPE=Release -DLEONIDA_BUILD_WINDOWS_RUNTIME=OFF
cmake --build build-linux --target root_signature_test host_cpu_test linux_shims_block1_test linux_shims_block2_test
./build-linux/root_signature_test
./build-linux/host_cpu_test
./build-linux/linux_shims_block1_test
./build-linux/linux_shims_block2_test
```
