// Synthetic Linux/POSIX contract test for the XboxBvhBuilder.dll shim (shims/xbox_bvh_builder.cpp).
// Exercises all 7 registered exports through rt::shims::find, proxy unwrapping via strong
// rt::d3d12_xs::{device_proxy_real_device,real_object_behind_proxy} hooks, postbuild filtering
// (0x10 offline-statistics skip, >16 cap), XDXR stream logging, CopyRaytracingAccelerationStructure,
// RehydrateRaytracingAccelerationStructureBatched2X (validation, source-only E_NOTIMPL, empty skip,
// PERFORM_UPDATE clearing, caller scratch, shim-allocated disjoint 256-byte-aligned scratch regions,
// scratch overflow refusal), scratch lifetime release in destructor, and LEONIDA_BVH_BUILDER=console.
//
//   xbox_bvh_builder_linux_test
//   LEONIDA_BVH_BUILDER=console xbox_bvh_builder_linux_test --console
//
// No Vulkan device required, no game files.
#include "../shims/win32_compat_d3d12_rt.h"
#include "../shims/shims.h"
#include "../src/xdxr_descs.h"

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

namespace rt::shims {
size_t xbox_bvh_builder_live_count();
}

namespace {

namespace xdxr = leonida::xdxr;

int g_checks = 0;
int g_failures = 0;

void check(bool condition, const char* what) {
    ++g_checks;
    std::printf("%s %s\n", condition ? "PASS" : "FAIL", what);
    if (!condition) ++g_failures;
}

constexpr const char kDll[] = "xboxbvhbuilder.dll";
constexpr const char kConstruct[] = "??0XboxBvhBuilder@@QEAA@PEAUID3D12Device11@@_N@Z";
constexpr const char kDestruct[] = "??1XboxBvhBuilder@@QEAA@XZ";
constexpr const char kMorton[] = "?Set64BitMortonCodes@XboxBvhBuilder@@QEAAX_N@Z";
constexpr const char kPrebuild[] =
    "?GetRaytracingAccelerationStructurePrebuildInfo@XboxBvhBuilder@@QEAAXPEBUD3D12_BUILD_RAYTRACING_ACCELERATION_"
    "STRUCTURE_INPUTS@@PEBUD3D12XBOX_XDXR_STREAM_DESC@@PEAUD3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO@@@Z";
constexpr const char kBatched[] =
    "?BuildRaytracingAccelerationStructureBatched2X@XboxBvhBuilder@@QEAAXPEAUID3D12GraphicsCommandList6@@IPEBUD3D12"
    "XBOX_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_BATCHED_DESC2@@@Z";
constexpr const char kCopy[] =
    "?CopyRaytracingAccelerationStructure@XboxBvhBuilder@@QEAAXPEAUID3D12GraphicsCommandList4@@_K1W4D3D12_"
    "RAYTRACING_ACCELERATION_STRUCTURE_COPY_MODE@@@Z";
constexpr const char kRehydrate[] =
    "?RehydrateRaytracingAccelerationStructureBatched2X@XboxBvhBuilder@@QEAAJPEAUID3D12GraphicsCommandList8@@IPEBU"
    "D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC@@PEB_K@Z";

using Construct = void* (*)(void*, void*, bool);
using Destruct = void (*)(void*);
using Morton = void (*)(void*, bool);
using Prebuild = void (*)(void*, const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS*, const xdxr::StreamDesc*,
                          D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO*);
using Batched = void (*)(void*, void*, UINT, const xdxr::BatchedDesc2*);
using Copy = void (*)(void*, void*, UINT64, UINT64, D3D12_RAYTRACING_ACCELERATION_STRUCTURE_COPY_MODE);
using Rehydrate = HRESULT (*)(void*, void*, UINT, const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC*,
                              const UINT64*);

template <class F>
F shim(const char* name) {
    return reinterpret_cast<F>(rt::shims::find(kDll, name));
}

bool guid_eq(REFIID a, REFIID b) { return std::memcmp(&a, &b, sizeof(GUID)) == 0; }

std::atomic<int> g_live_resources{0};

struct MockResource final : ID3D12Resource {
    std::atomic<ULONG> refs{1};
    D3D12_RESOURCE_DESC desc{};
    D3D12_GPU_VIRTUAL_ADDRESS va = 0;

    MockResource(const D3D12_RESOURCE_DESC& d, D3D12_GPU_VIRTUAL_ADDRESS a) : desc(d), va(a) {
        g_live_resources.fetch_add(1, std::memory_order_relaxed);
    }
    ~MockResource() { g_live_resources.fetch_sub(1, std::memory_order_relaxed); }

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override {
        if (!ppv) return E_POINTER;
        *ppv = nullptr;
        if (guid_eq(riid, __uuidof(IUnknown)) || guid_eq(riid, __uuidof(ID3D12Object)) ||
            guid_eq(riid, __uuidof(ID3D12DeviceChild)) || guid_eq(riid, __uuidof(ID3D12Resource))) {
            *ppv = static_cast<ID3D12Resource*>(this);
            AddRef();
            return S_OK;
        }
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return refs.fetch_add(1, std::memory_order_relaxed) + 1; }
    ULONG STDMETHODCALLTYPE Release() override {
        const ULONG n = refs.fetch_sub(1, std::memory_order_acq_rel) - 1;
        if (n == 0) delete this;
        return n;
    }
    HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID, UINT*, void*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID, UINT, const void*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(REFGUID, const IUnknown*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE SetName(LPCWSTR) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE GetDevice(REFIID, void**) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE Map(UINT, const D3D12_RANGE*, void**) override { return E_NOTIMPL; }
    void STDMETHODCALLTYPE Unmap(UINT, const D3D12_RANGE*) override {}
    D3D12_RESOURCE_DESC STDMETHODCALLTYPE GetDesc() override { return desc; }
    D3D12_GPU_VIRTUAL_ADDRESS STDMETHODCALLTYPE GetGPUVirtualAddress() override { return va; }
};

struct MockDevice5 final : ID3D12Device5 {
    std::atomic<ULONG> refs{1};
    UINT64 next_va = 0x100000;
    UINT64 force_scratch = 0;
    int prebuild_calls = 0;
    int created_buffers = 0;
    std::vector<UINT64> created_sizes;

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override {
        if (!ppv) return E_POINTER;
        *ppv = nullptr;
        if (guid_eq(riid, __uuidof(IUnknown)) || guid_eq(riid, __uuidof(ID3D12Object)) ||
            guid_eq(riid, __uuidof(ID3D12Device)) || guid_eq(riid, __uuidof(ID3D12Device5))) {
            *ppv = static_cast<ID3D12Device5*>(this);
            AddRef();
            return S_OK;
        }
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return refs.fetch_add(1, std::memory_order_relaxed) + 1; }
    ULONG STDMETHODCALLTYPE Release() override { return refs.fetch_sub(1, std::memory_order_acq_rel) - 1; }
    HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID, UINT*, void*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID, UINT, const void*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(REFGUID, const IUnknown*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE SetName(LPCWSTR) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE CreateCommittedResource(const D3D12_HEAP_PROPERTIES* props, D3D12_HEAP_FLAGS,
                                                      const D3D12_RESOURCE_DESC* desc, D3D12_RESOURCE_STATES,
                                                      const D3D12_CLEAR_VALUE*, REFIID riid, void** out) override {
        if (!props || !desc || !out) return E_INVALIDARG;
        if (!guid_eq(riid, __uuidof(ID3D12Resource))) return E_NOINTERFACE;
        const UINT64 va = next_va;
        next_va += (desc->Width + 0xFFull) & ~0xFFull;
        ++created_buffers;
        created_sizes.push_back(desc->Width);
        *out = new MockResource(*desc, va);
        return S_OK;
    }
    void STDMETHODCALLTYPE GetRaytracingAccelerationStructurePrebuildInfo(
        const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS* inputs,
        D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO* info) override {
        ++prebuild_calls;
        const UINT64 n = inputs ? inputs->NumDescs : 0;
        if (force_scratch) {
            info->ResultDataMaxSizeInBytes = 1024;
            info->ScratchDataSizeInBytes = force_scratch;
            info->UpdateScratchDataSizeInBytes = 256;
            return;
        }
        info->ResultDataMaxSizeInBytes = 512 + n * 256;
        info->ScratchDataSizeInBytes = 300 + n * 100;  // intentionally not 256-aligned
        info->UpdateScratchDataSizeInBytes = 256;
    }
};

struct RecordedBuild {
    D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC desc{};
    std::vector<D3D12_RAYTRACING_ACCELERATION_STRUCTURE_POSTBUILD_INFO_DESC> post;
};

struct RecordedCopy {
    D3D12_GPU_VIRTUAL_ADDRESS dst = 0;
    D3D12_GPU_VIRTUAL_ADDRESS src = 0;
    D3D12_RAYTRACING_ACCELERATION_STRUCTURE_COPY_MODE mode = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_COPY_MODE_CLONE;
};

struct MockList4 final : ID3D12GraphicsCommandList4 {
    std::atomic<ULONG> refs{1};
    std::vector<RecordedBuild> builds;
    std::vector<RecordedCopy> copies;

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override {
        if (!ppv) return E_POINTER;
        *ppv = nullptr;
        if (guid_eq(riid, __uuidof(IUnknown)) || guid_eq(riid, __uuidof(ID3D12Object)) ||
            guid_eq(riid, __uuidof(ID3D12DeviceChild)) || guid_eq(riid, __uuidof(ID3D12GraphicsCommandList4))) {
            *ppv = static_cast<ID3D12GraphicsCommandList4*>(this);
            AddRef();
            return S_OK;
        }
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return refs.fetch_add(1, std::memory_order_relaxed) + 1; }
    ULONG STDMETHODCALLTYPE Release() override { return refs.fetch_sub(1, std::memory_order_acq_rel) - 1; }
    HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID, UINT*, void*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID, UINT, const void*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(REFGUID, const IUnknown*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE SetName(LPCWSTR) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE GetDevice(REFIID, void**) override { return E_NOTIMPL; }
    void STDMETHODCALLTYPE BuildRaytracingAccelerationStructure(
        const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC* desc, UINT count,
        const D3D12_RAYTRACING_ACCELERATION_STRUCTURE_POSTBUILD_INFO_DESC* post) override {
        RecordedBuild rec;
        rec.desc = *desc;
        if (post && count) rec.post.assign(post, post + count);
        builds.push_back(std::move(rec));
    }
    void STDMETHODCALLTYPE CopyRaytracingAccelerationStructure(
        D3D12_GPU_VIRTUAL_ADDRESS dst, D3D12_GPU_VIRTUAL_ADDRESS src,
        D3D12_RAYTRACING_ACCELERATION_STRUCTURE_COPY_MODE mode) override {
        copies.push_back({dst, src, mode});
    }
};

struct NonDxrObject final : IUnknown {
    std::atomic<ULONG> refs{1};
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override {
        if (!ppv) return E_POINTER;
        *ppv = nullptr;
        if (guid_eq(riid, __uuidof(IUnknown))) {
            *ppv = this;
            AddRef();
            return S_OK;
        }
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return refs.fetch_add(1, std::memory_order_relaxed) + 1; }
    ULONG STDMETHODCALLTYPE Release() override { return refs.fetch_sub(1, std::memory_order_acq_rel) - 1; }
};

MockDevice5* g_proxy_target_device = nullptr;
MockList4* g_proxy_target_list = nullptr;
int g_fake_device_proxy = 0;
int g_fake_list_proxy = 0;

}  // namespace

// Strong overrides for the weak defaults in xbox_bvh_builder.cpp (simulates d3d12_xs_device proxies).
namespace rt::d3d12_xs {
ID3D12Device* device_proxy_real_device(const void* p) {
    return p == &g_fake_device_proxy ? g_proxy_target_device : nullptr;
}
IUnknown* real_object_behind_proxy(const void* p) {
    return p == &g_fake_list_proxy ? g_proxy_target_list : nullptr;
}
}  // namespace rt::d3d12_xs

int main(int argc, char** argv) {
    const bool console_mode = argc >= 2 && std::strcmp(argv[1], "--console") == 0;
    const auto construct = shim<Construct>(kConstruct);
    const auto destruct = shim<Destruct>(kDestruct);
    const auto morton = shim<Morton>(kMorton);
    const auto prebuild = shim<Prebuild>(kPrebuild);
    const auto batched = shim<Batched>(kBatched);
    const auto copy = shim<Copy>(kCopy);
    const auto rehydrate = shim<Rehydrate>(kRehydrate);

    if (console_mode) {
        check(!construct && !destruct && !morton && !prebuild && !batched && !copy && !rehydrate &&
                  !rt::shims::owns_dll(kDll),
              "LEONIDA_BVH_BUILDER=console registers none of the exports");
        std::printf("xbox_bvh_builder_linux_test: %d check(s), %d failure(s)\n", g_checks, g_failures);
        return g_failures ? 1 : 0;
    }

    check(construct && destruct && morton && prebuild && batched && copy && rehydrate && rt::shims::owns_dll(kDll),
          "all 7 XboxBvhBuilder.dll exports are registered");
    if (g_failures) return 1;

    MockDevice5 device;
    MockList4 list;
    NonDxrObject plain;
    g_proxy_target_device = &device;
    g_proxy_target_list = &list;

    // 1. Storage untouched & refcount handling.
    alignas(16) unsigned char builder[256];
    std::memset(builder, 0xab, sizeof(builder));
    check(construct(builder, &device, true) == builder, "constructor returns `this`");
    bool untouched = true;
    for (unsigned char b : builder) untouched = untouched && b == 0xab;
    check(untouched && rt::shims::xbox_bvh_builder_live_count() == 1,
          "builder storage is untouched and tracked in the side table");
    check(device.refs.load() == 2, "builder holds one reference on ID3D12Device5");
    morton(builder, true);

    // 2. Proxy unwrapping (both device and command list proxies).
    alignas(16) unsigned char proxied_builder[64];
    std::memset(proxied_builder, 0xcd, sizeof(proxied_builder));
    check(construct(proxied_builder, &g_fake_device_proxy, false) == proxied_builder,
          "constructor accepts a device proxy");
    check(rt::shims::xbox_bvh_builder_live_count() == 2 && device.refs.load() == 3,
          "device proxy unwraps to the real ID3D12Device5");

    D3D12_RAYTRACING_GEOMETRY_DESC geom{};
    geom.Type = D3D12_RAYTRACING_GEOMETRY_TYPE_TRIANGLES;
    geom.Flags = D3D12_RAYTRACING_GEOMETRY_FLAG_OPAQUE;
    geom.Triangles.VertexFormat = static_cast<DXGI_FORMAT>(6);  // DXGI_FORMAT_R32G32B32_FLOAT
    geom.Triangles.VertexCount = 9;
    geom.Triangles.VertexBuffer = {0x4000, 12};

    D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS blas_inputs{};
    blas_inputs.Type = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL;
    blas_inputs.Flags = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PREFER_FAST_TRACE |
                        D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_ALLOW_COMPACTION;
    blas_inputs.DescsLayout = D3D12_ELEMENTS_LAYOUT_ARRAY;
    blas_inputs.NumDescs = 1;
    blas_inputs.pGeometryDescs = &geom;

    const xdxr::StreamRecord2 rec2{2, 0, -1.0f, 0.0f};
    const xdxr::StreamDesc stream{sizeof(rec2), &rec2};
    D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO info{}, direct_info{};
    prebuild(proxied_builder, &blas_inputs, &stream, &info);
    device.GetRaytracingAccelerationStructurePrebuildInfo(&blas_inputs, &direct_info);
    check(info.ResultDataMaxSizeInBytes == direct_info.ResultDataMaxSizeInBytes &&
              info.ScratchDataSizeInBytes == direct_info.ScratchDataSizeInBytes && device.prebuild_calls == 2,
          "prebuild info forwards to the real device behind the proxy");

    // Non-DXR device yields zero sizes without crashing.
    alignas(16) unsigned char nondxr_builder[64];
    construct(nondxr_builder, &plain, false);
    D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO zero_info{99, 99, 99};
    prebuild(nondxr_builder, &blas_inputs, nullptr, &zero_info);
    check(zero_info.ResultDataMaxSizeInBytes == 0 && zero_info.ScratchDataSizeInBytes == 0,
          "prebuild info returns zeroes when the device lacks ID3D12Device5");
    destruct(nondxr_builder);

    // 3. BuildRaytracingAccelerationStructureBatched2X: postbuild cap (>16) and 0x10 skip at index 17.
    xdxr::PostbuildInfoDesc ok_posts[20]{};
    xdxr::PostbuildInfoDesc stat_posts[20]{};
    for (UINT i = 0; i < 20; ++i) {
        ok_posts[i] = {0x2000 + 8ull * i, D3D12_RAYTRACING_ACCELERATION_STRUCTURE_POSTBUILD_INFO_COMPACTED_SIZE, 0};
        stat_posts[i] = ok_posts[i];
    }
    stat_posts[17].info_type = xdxr::kPostbuildInfoOfflineStatistics;

    xdxr::BatchedDesc2 batch[2]{};
    std::memcpy(&batch[0].inputs, &blas_inputs, sizeof(blas_inputs));
    batch[0].dest_acceleration_structure_data = 0x10000;
    batch[0].scratch_acceleration_structure_data = 0x20000;
    batch[0].num_postbuild_info_descs = 20;
    batch[0].postbuild_info_descs = ok_posts;
    batch[0].stream = stream;

    std::memcpy(&batch[1].inputs, &blas_inputs, sizeof(blas_inputs));
    batch[1].dest_acceleration_structure_data = 0x30000;
    batch[1].scratch_acceleration_structure_data = 0x40000;
    batch[1].num_postbuild_info_descs = 20;
    batch[1].postbuild_info_descs = stat_posts;

    batched(builder, &g_fake_list_proxy, 2, batch);
    batched(builder, &g_fake_list_proxy, 0, nullptr);
    batched(builder, nullptr, 1, batch);
    check(list.builds.size() == 1, "batched build unwraps list proxy and skips element with 0x10 at index 17");
    if (list.builds.size() == 1) {
        check(list.builds[0].desc.DestAccelerationStructureData == 0x10000 && list.builds[0].post.size() == 16 &&
                  list.builds[0].post[15].DestBuffer == 0x2000 + 8ull * 15,
              "batched build keeps first 16 postbuild descriptions in order");
    }

    // 4. CopyRaytracingAccelerationStructure.
    copy(builder, &g_fake_list_proxy, 0x50000, 0x10000, D3D12_RAYTRACING_ACCELERATION_STRUCTURE_COPY_MODE_COMPACT);
    check(list.copies.size() == 1 && list.copies[0].dst == 0x50000 && list.copies[0].src == 0x10000 &&
              list.copies[0].mode == D3D12_RAYTRACING_ACCELERATION_STRUCTURE_COPY_MODE_COMPACT,
          "CopyRaytracingAccelerationStructure forwards through unwrapped list proxy");

    // 5. RehydrateRaytracingAccelerationStructureBatched2X.
    list.builds.clear();
    D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC rehydrate_desc{};
    rehydrate_desc.DestAccelerationStructureData = 0x60000;
    rehydrate_desc.Inputs = blas_inputs;
    rehydrate_desc.ScratchAccelerationStructureData = 0x70000;
    const UINT64 src_stream = 0x80000;

    check(rehydrate(builder, nullptr, 1, &rehydrate_desc, &src_stream) == E_INVALIDARG,
          "rehydrate rejects null list");
    check(rehydrate(builder, &list, 1, nullptr, &src_stream) == E_INVALIDARG, "rehydrate rejects null descs");
    check(rehydrate(builder, &list, 0, nullptr, nullptr) == S_OK, "rehydrate with count 0 returns S_OK");
    check(rehydrate(builder, &plain, 1, &rehydrate_desc, &src_stream) == E_NOINTERFACE,
          "rehydrate rejects list without ID3D12GraphicsCommandList4");

    D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC source_only{};
    source_only.DestAccelerationStructureData = 0x60000;
    check(rehydrate(builder, &list, 1, &source_only, &src_stream) == E_NOTIMPL && list.builds.empty(),
          "rehydrate refuses source-only stream with E_NOTIMPL");

    D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC empty_desc{};
    check(rehydrate(builder, &list, 1, &empty_desc, nullptr) == S_OK && list.builds.empty(),
          "rehydrate skips empty geometry without issuing a build");

    // Batch of 2 without caller scratch, second asks for PERFORM_UPDATE with source stream.
    D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC pair[2]{};
    pair[0].DestAccelerationStructureData = 0x90000;
    pair[0].Inputs = blas_inputs;
    pair[1].DestAccelerationStructureData = 0xA0000;
    pair[1].Inputs = blas_inputs;
    pair[1].Inputs.NumDescs = 2;
    pair[1].Inputs.Flags |= D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PERFORM_UPDATE;
    pair[1].SourceAccelerationStructureData = src_stream;

    check(rehydrate(builder, &list, 2, pair, nullptr) == S_OK,
          "rehydrate allocates scratch for batch of two without caller scratch");
    check(list.builds.size() == 2 && device.created_buffers == 1 && g_live_resources.load() == 1,
          "batch allocates one shared scratch buffer held by the builder");
    if (list.builds.size() == 2) {
        const UINT64 s0 = list.builds[0].desc.ScratchAccelerationStructureData;
        const UINT64 s1 = list.builds[1].desc.ScratchAccelerationStructureData;
        // Prebuild scratch sizes: 400 (aligned 512) + 500 (aligned 512) = 1024 bytes.
        check(s0 != 0 && (s0 % 256) == 0 && s1 == s0 + 512 && device.created_sizes[0] == 1024,
              "batch elements receive disjoint 256-byte-aligned scratch regions");
        check((list.builds[1].desc.Inputs.Flags &
               D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PERFORM_UPDATE) == 0 &&
                  list.builds[1].desc.SourceAccelerationStructureData == 0,
              "rehydrate clears PERFORM_UPDATE and SourceAccelerationStructureData");
    }

    // Scratch size overflow skips the build cleanly instead of wrapping.
    list.builds.clear();
    device.force_scratch = UINT64_MAX - 10;
    pair[0].ScratchAccelerationStructureData = 0;
    check(rehydrate(builder, &list, 1, pair, nullptr) == S_OK && list.builds.empty() && device.created_buffers == 1,
          "rehydrate skips overflowing scratch size without allocating");
    device.force_scratch = 0;

    // 6. Destruction releases kept scratch buffers and device references.
    destruct(proxied_builder);
    destruct(builder);
    destruct(builder);  // double destruct is ignored
    check(rt::shims::xbox_bvh_builder_live_count() == 0 && g_live_resources.load() == 0 && device.refs.load() == 1,
          "destructor releases kept scratch buffers and device references");
    check(list.refs.load() == 1, "all temporary list references are released");

    std::printf("xbox_bvh_builder_linux_test: %d check(s), %d failure(s)\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
