// Minimal Win32 COM / OLE / WASAPI / SpatialAudio compatibility layer for Linux/POSIX.
// Included only when !_WIN32 by com_shim.cpp, silent_audio.{h,cpp}, and their tests.
// Zero overhead and zero changes on _WIN32 builds.
#pragma once

#ifndef _WIN32

#include "win32_compat.h"

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <mutex>

#include <pthread.h>
#include <sys/random.h>

// ---- Common scalar & error types --------------------------------------------------------------------------------

using UINT32 = uint32_t;
using UINT64 = uint64_t;
using VARTYPE = uint16_t;
using LPOLESTR = wchar_t*;
using LPCGUID = const GUID*;
using PCHAR = char*;
using PWCHAR = wchar_t*;
using REFERENCE_TIME = int64_t;

inline constexpr GUID GUID_NULL = {0, 0, 0, {0, 0, 0, 0, 0, 0, 0, 0}};

inline constexpr HRESULT RPC_E_CHANGED_MODE = static_cast<HRESULT>(0x80010106u);
inline constexpr HRESULT CO_E_NOTINITIALIZED = static_cast<HRESULT>(0x800401F0u);
inline constexpr HRESULT REGDB_E_CLASSNOTREG = static_cast<HRESULT>(0x80040154u);
inline constexpr HRESULT STG_E_ACCESSDENIED = static_cast<HRESULT>(0x80030005u);

inline constexpr DWORD STGM_READ = 0x00000000u;
inline constexpr DWORD STGM_WRITE = 0x00000001u;
inline constexpr DWORD STGM_READWRITE = 0x00000002u;

inline constexpr DWORD CLSCTX_INPROC_SERVER = 0x1u;
inline constexpr DWORD CLSCTX_INPROC_HANDLER = 0x2u;
inline constexpr DWORD CLSCTX_LOCAL_SERVER = 0x4u;
inline constexpr DWORD CLSCTX_REMOTE_SERVER = 0x10u;
inline constexpr DWORD CLSCTX_ALL =
    CLSCTX_INPROC_SERVER | CLSCTX_INPROC_HANDLER | CLSCTX_LOCAL_SERVER | CLSCTX_REMOTE_SERVER;

inline constexpr DWORD COINIT_MULTITHREADED = 0x0u;
inline constexpr DWORD COINIT_APARTMENTTHREADED = 0x2u;
inline constexpr DWORD COINIT_DISABLE_OLE1DDE = 0x4u;
inline constexpr DWORD COINIT_SPEED_OVER_MEMORY = 0x8u;

inline constexpr DWORD TLS_OUT_OF_INDEXES = 0xFFFFFFFFu;

// ---- TLS slots (pthread_key_t backed) ---------------------------------------------------------------------------

namespace win32_compat_com_detail {
struct TlsTable {
    static constexpr uint32_t kMaxSlots = 512;
    std::mutex mu;
    std::atomic<uint32_t> count{0};
    std::array<pthread_key_t, kMaxSlots> keys{};
};
inline TlsTable& tls_table() noexcept {
    // Intentionally immortal so late teardown / atexit callbacks can safely read slots.
    static auto* t = new TlsTable();
    return *t;
}
struct HostComState {
    uint32_t depth = 0;
    bool is_sta = false;
};
inline HostComState& host_com_state() noexcept {
    // Plain POD thread_local: zero C++ destructors registered.
    static thread_local HostComState s{};
    return s;
}
}  // namespace win32_compat_com_detail

inline DWORD TlsAlloc() noexcept {
    auto& t = win32_compat_com_detail::tls_table();
    std::lock_guard<std::mutex> lock(t.mu);
    const uint32_t idx = t.count.load(std::memory_order_relaxed);
    if (idx >= win32_compat_com_detail::TlsTable::kMaxSlots) {
        return TLS_OUT_OF_INDEXES;
    }
    pthread_key_t key{};
    if (::pthread_key_create(&key, nullptr) != 0) {
        return TLS_OUT_OF_INDEXES;
    }
    t.keys[idx] = key;
    t.count.store(idx + 1, std::memory_order_release);
    return idx;
}

inline LPVOID TlsGetValue(DWORD index) noexcept {
    auto& t = win32_compat_com_detail::tls_table();
    if (index >= t.count.load(std::memory_order_acquire)) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return nullptr;
    }
    SetLastError(ERROR_SUCCESS);
    return ::pthread_getspecific(t.keys[index]);
}

inline BOOL TlsSetValue(DWORD index, LPVOID value) noexcept {
    auto& t = win32_compat_com_detail::tls_table();
    if (index >= t.count.load(std::memory_order_acquire)) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    if (::pthread_setspecific(t.keys[index], value) != 0) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return FALSE;
    }
    return TRUE;
}

// ---- Per-thread COM apartment & helper APIs ---------------------------------------------------------------------

enum APTTYPE {
    APTTYPE_CURRENT = -1,
    APTTYPE_STA = 0,
    APTTYPE_MTA = 1,
    APTTYPE_NA = 2,
    APTTYPE_MAINSTA = 3,
};

enum APTTYPEQUALIFIER {
    APTTYPEQUALIFIER_NONE = 0,
};

inline HRESULT CoInitializeEx(LPVOID reserved, DWORD coinit) noexcept {
    if (reserved != nullptr) return E_INVALIDARG;
    auto& s = win32_compat_com_detail::host_com_state();
    const bool want_sta = (coinit & COINIT_APARTMENTTHREADED) != 0;
    if (s.depth == 0) {
        s.depth = 1;
        s.is_sta = want_sta;
        return S_OK;
    }
    if (s.is_sta != want_sta) return RPC_E_CHANGED_MODE;
    ++s.depth;
    return S_FALSE;
}

inline void CoUninitialize() noexcept {
    auto& s = win32_compat_com_detail::host_com_state();
    if (s.depth > 0) --s.depth;
}

inline HRESULT CoGetApartmentType(APTTYPE* apt, APTTYPEQUALIFIER* qual) noexcept {
    if (!apt || !qual) return E_POINTER;
    *qual = APTTYPEQUALIFIER_NONE;
    auto& s = win32_compat_com_detail::host_com_state();
    if (s.depth == 0) return CO_E_NOTINITIALIZED;
    *apt = s.is_sta ? APTTYPE_STA : APTTYPE_MTA;
    return S_OK;
}

inline HRESULT CoCreateInstance(REFCLSID, LPUNKNOWN, DWORD, REFIID, LPVOID* ppv) noexcept {
    if (!ppv) return E_POINTER;
    *ppv = nullptr;
    return REGDB_E_CLASSNOTREG;
}

inline LPVOID CoTaskMemAlloc(size_t cb) noexcept { return std::malloc(cb ? cb : 1); }

inline void CoTaskMemFree(LPVOID pv) noexcept { std::free(pv); }

inline HRESULT CoCreateGuid(GUID* guid) noexcept {
    if (!guid) return E_INVALIDARG;
    auto* dst = reinterpret_cast<uint8_t*>(guid);
    size_t filled = 0;
    while (filled < sizeof(GUID)) {
        const ssize_t n = ::getrandom(dst + filled, sizeof(GUID) - filled, 0);
        if (n > 0) {
            filled += static_cast<size_t>(n);
        } else if (errno != EINTR) {
            return E_FAIL;
        }
    }
    // RFC 4122 version 4 UUID bits.
    guid->Data3 = static_cast<uint16_t>((guid->Data3 & 0x0FFFu) | 0x4000u);
    guid->Data4[0] = static_cast<uint8_t>((guid->Data4[0] & 0x3Fu) | 0x80u);
    return S_OK;
}

inline int StringFromGUID2(REFGUID rguid, LPOLESTR lpsz, int cch_max) noexcept {
    if (!lpsz || cch_max < 39) return 0;
    const int n = std::swprintf(
        lpsz, static_cast<size_t>(cch_max),
        L"{%08X-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X}",
        static_cast<unsigned>(rguid.Data1), static_cast<unsigned>(rguid.Data2), static_cast<unsigned>(rguid.Data3),
        static_cast<unsigned>(rguid.Data4[0]), static_cast<unsigned>(rguid.Data4[1]),
        static_cast<unsigned>(rguid.Data4[2]), static_cast<unsigned>(rguid.Data4[3]),
        static_cast<unsigned>(rguid.Data4[4]), static_cast<unsigned>(rguid.Data4[5]),
        static_cast<unsigned>(rguid.Data4[6]), static_cast<unsigned>(rguid.Data4[7]));
    return n == 38 ? 39 : 0;
}

// ---- PROPVARIANT / PROPERTYKEY ----------------------------------------------------------------------------------

inline constexpr VARTYPE VT_EMPTY = 0;
inline constexpr VARTYPE VT_UI4 = 19;
inline constexpr VARTYPE VT_LPWSTR = 31;
inline constexpr VARTYPE VT_BLOB = 65;

struct BLOB {
    ULONG cbSize;
    BYTE* pBlobData;
};

struct PROPVARIANT {
    VARTYPE vt;
    WORD wReserved1;
    WORD wReserved2;
    WORD wReserved3;
    union {
        ULONG ulVal;
        LPWSTR pwszVal;
        BLOB blob;
    };
};
using REFPROPVARIANT = const PROPVARIANT&;

struct PROPERTYKEY {
    GUID fmtid;
    DWORD pid;
};
using REFPROPERTYKEY = const PROPERTYKEY&;

inline void PropVariantInit(PROPVARIANT* pvar) noexcept {
    if (pvar) std::memset(pvar, 0, sizeof(*pvar));
}

inline HRESULT PropVariantClear(PROPVARIANT* pvar) noexcept {
    if (!pvar) return S_OK;
    if (pvar->vt == VT_LPWSTR && pvar->pwszVal) {
        CoTaskMemFree(pvar->pwszVal);
    } else if (pvar->vt == VT_BLOB && pvar->blob.pBlobData) {
        CoTaskMemFree(pvar->blob.pBlobData);
    }
    std::memset(pvar, 0, sizeof(*pvar));
    return S_OK;
}

// ---- WAVEFORMAT / MMDevice / WASAPI / SpatialAudio constants & structs ------------------------------------------

inline constexpr WORD WAVE_FORMAT_PCM = 0x0001;
inline constexpr WORD WAVE_FORMAT_IEEE_FLOAT = 0x0003;
inline constexpr WORD WAVE_FORMAT_EXTENSIBLE = 0xFFFE;

struct WAVEFORMATEX {
    WORD wFormatTag;
    WORD nChannels;
    DWORD nSamplesPerSec;
    DWORD nAvgBytesPerSec;
    WORD nBlockAlign;
    WORD wBitsPerSample;
    WORD cbSize;
};

struct WAVEFORMATEXTENSIBLE {
    WAVEFORMATEX Format;
    union {
        WORD wValidBitsPerSample;
        WORD wSamplesPerBlock;
        WORD wReserved;
    } Samples;
    DWORD dwChannelMask;
    GUID SubFormat;
};

enum EDataFlow {
    eRender = 0,
    eCapture = 1,
    eAll = 2,
};

enum ERole {
    eConsole = 0,
    eMultimedia = 1,
    eCommunications = 2,
};

inline constexpr DWORD DEVICE_STATE_ACTIVE = 0x00000001u;
inline constexpr DWORD DEVICE_STATE_DISABLED = 0x00000002u;
inline constexpr DWORD DEVICE_STATE_NOTPRESENT = 0x00000004u;
inline constexpr DWORD DEVICE_STATE_UNPLUGGED = 0x00000008u;
inline constexpr DWORD DEVICE_STATEMASK_ALL = 0x0000000Fu;

enum AUDCLNT_SHAREMODE {
    AUDCLNT_SHAREMODE_SHARED = 0,
    AUDCLNT_SHAREMODE_EXCLUSIVE = 1,
};

inline constexpr DWORD AUDCLNT_STREAMFLAGS_CROSSPROCESS = 0x00010000u;
inline constexpr DWORD AUDCLNT_STREAMFLAGS_LOOPBACK = 0x00020000u;
inline constexpr DWORD AUDCLNT_STREAMFLAGS_EVENTCALLBACK = 0x00040000u;
inline constexpr DWORD AUDCLNT_BUFFERFLAGS_SILENT = 0x00000002u;
inline constexpr DWORD AUDIOCLOCK_CHARACTERISTIC_FIXED_FREQ = 0x00000001u;

inline constexpr HRESULT AUDCLNT_E_NOT_INITIALIZED = static_cast<HRESULT>(0x88890001u);
inline constexpr HRESULT AUDCLNT_E_ALREADY_INITIALIZED = static_cast<HRESULT>(0x88890002u);
inline constexpr HRESULT AUDCLNT_E_WRONG_ENDPOINT_TYPE = static_cast<HRESULT>(0x88890003u);
inline constexpr HRESULT AUDCLNT_E_NOT_STOPPED = static_cast<HRESULT>(0x88890005u);
inline constexpr HRESULT AUDCLNT_E_BUFFER_TOO_LARGE = static_cast<HRESULT>(0x88890006u);
inline constexpr HRESULT AUDCLNT_E_OUT_OF_ORDER = static_cast<HRESULT>(0x88890007u);
inline constexpr HRESULT AUDCLNT_E_UNSUPPORTED_FORMAT = static_cast<HRESULT>(0x88890008u);
inline constexpr HRESULT AUDCLNT_E_INVALID_SIZE = static_cast<HRESULT>(0x88890009u);
inline constexpr HRESULT AUDCLNT_E_EXCLUSIVE_MODE_NOT_ALLOWED = static_cast<HRESULT>(0x8889000Eu);
inline constexpr HRESULT AUDCLNT_E_EVENTHANDLE_NOT_EXPECTED = static_cast<HRESULT>(0x88890011u);
inline constexpr HRESULT AUDCLNT_E_EVENTHANDLE_NOT_SET = static_cast<HRESULT>(0x88890014u);
inline constexpr HRESULT AUDCLNT_E_BUFFER_OPERATION_PENDING = static_cast<HRESULT>(0x88890018u);

enum AUDIO_STREAM_CATEGORY {
    AudioCategory_Other = 0,
    AudioCategory_ForegroundOnlyMedia = 1,
    AudioCategory_Communications = 3,
    AudioCategory_Alerts = 4,
    AudioCategory_SoundEffects = 5,
    AudioCategory_GameEffects = 6,
    AudioCategory_GameMedia = 7,
    AudioCategory_GameChat = 8,
    AudioCategory_Speech = 9,
    AudioCategory_Movie = 10,
    AudioCategory_Media = 11,
};

struct AudioClientProperties {
    UINT32 cbSize;
    BOOL bIsOffload;
    AUDIO_STREAM_CATEGORY eCategory;
    DWORD Options;
};

enum AudioObjectType : uint32_t {
    AudioObjectType_None = 0,
    AudioObjectType_Dynamic = 1u << 0,
    AudioObjectType_FrontLeft = 1u << 1,
    AudioObjectType_FrontRight = 1u << 2,
    AudioObjectType_FrontCenter = 1u << 3,
    AudioObjectType_LowFrequency = 1u << 4,
    AudioObjectType_SideLeft = 1u << 5,
    AudioObjectType_SideRight = 1u << 6,
    AudioObjectType_BackLeft = 1u << 7,
    AudioObjectType_BackRight = 1u << 8,
};

inline constexpr HRESULT SPTLAUDCLNT_E_DESTROYED = static_cast<HRESULT>(0x88890100u);
inline constexpr HRESULT SPTLAUDCLNT_E_OUT_OF_ORDER = static_cast<HRESULT>(0x88890101u);
inline constexpr HRESULT SPTLAUDCLNT_E_RESOURCES_INVALIDATED = static_cast<HRESULT>(0x88890102u);
inline constexpr HRESULT SPTLAUDCLNT_E_NO_MORE_OBJECTS = static_cast<HRESULT>(0x88890103u);
inline constexpr HRESULT SPTLAUDCLNT_E_PROPERTY_NOT_SUPPORTED = static_cast<HRESULT>(0x88890104u);
inline constexpr HRESULT SPTLAUDCLNT_E_ERRORS_IN_OBJECT_CALLS = static_cast<HRESULT>(0x88890105u);
inline constexpr HRESULT SPTLAUDCLNT_E_METADATA_FORMAT_NOT_SUPPORTED = static_cast<HRESULT>(0x88890106u);
inline constexpr HRESULT SPTLAUDCLNT_E_STREAM_NOT_AVAILABLE = static_cast<HRESULT>(0x88890107u);
inline constexpr HRESULT SPTLAUDCLNT_E_INVALID_LICENSE = static_cast<HRESULT>(0x88890108u);
inline constexpr HRESULT SPTLAUDCLNT_E_STREAM_NOT_STOPPED = static_cast<HRESULT>(0x8889010Au);
inline constexpr HRESULT SPTLAUDCLNT_E_STATIC_OBJECT_NOT_AVAILABLE = static_cast<HRESULT>(0x8889010Bu);
inline constexpr HRESULT SPTLAUDCLNT_E_OBJECT_ALREADY_ACTIVE = static_cast<HRESULT>(0x8889010Cu);

struct ISpatialAudioObjectRenderStreamNotify;

struct SpatialAudioObjectRenderStreamActivationParams {
    const WAVEFORMATEX* ObjectFormat;
    AudioObjectType StaticObjectTypeMask;
    UINT32 MinDynamicObjectCount;
    UINT32 MaxDynamicObjectCount;
    AUDIO_STREAM_CATEGORY Category;
    HANDLE EventHandle;
    ISpatialAudioObjectRenderStreamNotify* NotifyObject;
};

// ---- COM Interfaces ---------------------------------------------------------------------------------------------

struct IPropertyStore : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetCount(DWORD* cProps) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetAt(DWORD iProp, PROPERTYKEY* pkey) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetValue(REFPROPERTYKEY key, PROPVARIANT* pv) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetValue(REFPROPERTYKEY key, REFPROPVARIANT propvar) = 0;
    virtual HRESULT STDMETHODCALLTYPE Commit() = 0;
};

struct IMMEndpoint : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetDataFlow(EDataFlow* pDataFlow) = 0;
};

struct IMMDevice : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE Activate(REFIID iid, DWORD dwClsCtx, PROPVARIANT* pActivationParams,
                                               void** ppInterface) = 0;
    virtual HRESULT STDMETHODCALLTYPE OpenPropertyStore(DWORD stgmAccess, IPropertyStore** ppProperties) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetId(LPWSTR* ppstrId) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetState(DWORD* pdwState) = 0;
};

struct IMMDeviceCollection : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetCount(UINT* pcDevices) = 0;
    virtual HRESULT STDMETHODCALLTYPE Item(UINT nDevice, IMMDevice** ppDevice) = 0;
};

struct IMMNotificationClient : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE OnDeviceStateChanged(LPCWSTR pwstrDeviceId, DWORD dwNewState) = 0;
    virtual HRESULT STDMETHODCALLTYPE OnDeviceAdded(LPCWSTR pwstrDeviceId) = 0;
    virtual HRESULT STDMETHODCALLTYPE OnDeviceRemoved(LPCWSTR pwstrDeviceId) = 0;
    virtual HRESULT STDMETHODCALLTYPE OnDefaultDeviceChanged(EDataFlow flow, ERole role,
                                                             LPCWSTR pwstrDefaultDeviceId) = 0;
    virtual HRESULT STDMETHODCALLTYPE OnPropertyValueChanged(LPCWSTR pwstrDeviceId, const PROPERTYKEY key) = 0;
};

struct IMMDeviceEnumerator : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE EnumAudioEndpoints(EDataFlow dataFlow, DWORD dwStateMask,
                                                         IMMDeviceCollection** ppDevices) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetDefaultAudioEndpoint(EDataFlow dataFlow, ERole role,
                                                              IMMDevice** ppEndpoint) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetDevice(LPCWSTR pwstrId, IMMDevice** ppDevice) = 0;
    virtual HRESULT STDMETHODCALLTYPE RegisterEndpointNotificationCallback(IMMNotificationClient* pClient) = 0;
    virtual HRESULT STDMETHODCALLTYPE UnregisterEndpointNotificationCallback(IMMNotificationClient* pClient) = 0;
};

struct IAudioClient : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE Initialize(AUDCLNT_SHAREMODE ShareMode, DWORD StreamFlags,
                                                 REFERENCE_TIME hnsBufferDuration, REFERENCE_TIME hnsPeriodicity,
                                                 const WAVEFORMATEX* pFormat, const GUID* AudioSessionGuid) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetBufferSize(UINT32* pNumBufferFrames) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetStreamLatency(REFERENCE_TIME* phnsLatency) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetCurrentPadding(UINT32* pNumPaddingFrames) = 0;
    virtual HRESULT STDMETHODCALLTYPE IsFormatSupported(AUDCLNT_SHAREMODE ShareMode, const WAVEFORMATEX* pFormat,
                                                        WAVEFORMATEX** ppClosestMatch) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetMixFormat(WAVEFORMATEX** ppDeviceFormat) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetDevicePeriod(REFERENCE_TIME* phnsDefaultDevicePeriod,
                                                      REFERENCE_TIME* phnsMinimumDevicePeriod) = 0;
    virtual HRESULT STDMETHODCALLTYPE Start() = 0;
    virtual HRESULT STDMETHODCALLTYPE Stop() = 0;
    virtual HRESULT STDMETHODCALLTYPE Reset() = 0;
    virtual HRESULT STDMETHODCALLTYPE SetEventHandle(HANDLE eventHandle) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetService(REFIID riid, void** ppv) = 0;
};

struct IAudioClient2 : public IAudioClient {
    virtual HRESULT STDMETHODCALLTYPE IsOffloadCapable(AUDIO_STREAM_CATEGORY Category, BOOL* pbOffloadCapable) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetClientProperties(const AudioClientProperties* pProperties) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetBufferSizeLimits(const WAVEFORMATEX* pFormat, BOOL bEventDriven,
                                                          REFERENCE_TIME* phnsMinBufferDuration,
                                                          REFERENCE_TIME* phnsMaxBufferDuration) = 0;
};

struct IAudioClient3 : public IAudioClient2 {
    virtual HRESULT STDMETHODCALLTYPE GetSharedModeEnginePeriod(const WAVEFORMATEX* pFormat,
                                                                UINT32* pDefaultPeriodInFrames,
                                                                UINT32* pFundamentalPeriodInFrames,
                                                                UINT32* pMinPeriodInFrames,
                                                                UINT32* pMaxPeriodInFrames) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetCurrentSharedModeEnginePeriod(WAVEFORMATEX** ppFormat,
                                                                       UINT32* pCurrentPeriodInFrames) = 0;
    virtual HRESULT STDMETHODCALLTYPE InitializeSharedAudioStream(DWORD StreamFlags, UINT32 PeriodInFrames,
                                                                  const WAVEFORMATEX* pFormat,
                                                                  const GUID* AudioSessionGuid) = 0;
};

struct IAudioRenderClient : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetBuffer(UINT32 NumFramesRequested, BYTE** ppData) = 0;
    virtual HRESULT STDMETHODCALLTYPE ReleaseBuffer(UINT32 NumFramesWritten, DWORD dwFlags) = 0;
};

struct IAudioClock : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetFrequency(UINT64* pu64Frequency) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetPosition(UINT64* pu64Position, UINT64* pu64QPCPosition) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetCharacteristics(DWORD* pdwCharacteristics) = 0;
};

struct ISimpleAudioVolume : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE SetMasterVolume(float fLevel, const GUID* EventContext) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetMasterVolume(float* pfLevel) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetMute(BOOL bMute, const GUID* EventContext) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetMute(BOOL* pbMute) = 0;
};

struct IAudioStreamVolume : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetChannelCount(UINT32* pdwCount) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetChannelVolume(UINT32 dwIndex, const float fLevel) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetChannelVolume(UINT32 dwIndex, float* pfLevel) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetAllVolumes(UINT32 dwCount, const float* pfVolumes) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetAllVolumes(UINT32 dwCount, float* pfVolumes) = 0;
};

struct IAudioFormatEnumerator : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetCount(UINT32* count) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetFormat(UINT32 index, WAVEFORMATEX** format) = 0;
};

struct ISpatialAudioObjectBase : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetBuffer(BYTE** buffer, UINT32* bufferLength) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetEndOfStream(UINT32 frameCount) = 0;
    virtual HRESULT STDMETHODCALLTYPE IsActive(BOOL* isActive) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetAudioObjectType(AudioObjectType* audioObjectType) = 0;
};

struct ISpatialAudioObject : public ISpatialAudioObjectBase {
    virtual HRESULT STDMETHODCALLTYPE SetPosition(float x, float y, float z) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetVolume(float volume) = 0;
};

struct ISpatialAudioObjectRenderStreamBase : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetAvailableDynamicObjectCount(UINT32* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetService(REFIID riid, void** service) = 0;
    virtual HRESULT STDMETHODCALLTYPE Start() = 0;
    virtual HRESULT STDMETHODCALLTYPE Stop() = 0;
    virtual HRESULT STDMETHODCALLTYPE Reset() = 0;
    virtual HRESULT STDMETHODCALLTYPE BeginUpdatingAudioObjects(UINT32* availableDynamicObjectCount,
                                                                UINT32* frameCountPerBuffer) = 0;
    virtual HRESULT STDMETHODCALLTYPE EndUpdatingAudioObjects() = 0;
};

struct ISpatialAudioObjectRenderStream : public ISpatialAudioObjectRenderStreamBase {
    virtual HRESULT STDMETHODCALLTYPE ActivateSpatialAudioObject(AudioObjectType type,
                                                                 ISpatialAudioObject** audioObject) = 0;
};

struct ISpatialAudioClient : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetStaticObjectPosition(AudioObjectType type, float* x, float* y, float* z) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetNativeStaticObjectTypeMask(AudioObjectType* mask) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetMaxDynamicObjectCount(UINT32* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetSupportedAudioObjectFormatEnumerator(
        IAudioFormatEnumerator** enumerator) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetMaxFrameCount(const WAVEFORMATEX* objectFormat, UINT32* frameCountPerBuffer) = 0;
    virtual HRESULT STDMETHODCALLTYPE IsAudioObjectFormatSupported(const WAVEFORMATEX* objectFormat) = 0;
    virtual HRESULT STDMETHODCALLTYPE IsSpatialAudioStreamAvailable(REFIID streamUuid,
                                                                    const PROPVARIANT* auxiliaryInfo) = 0;
    virtual HRESULT STDMETHODCALLTYPE ActivateSpatialAudioStream(const PROPVARIANT* activationParams, REFIID riid,
                                                                 void** stream) = 0;
};

struct ISpatialAudioClient2 : public ISpatialAudioClient {
    virtual HRESULT STDMETHODCALLTYPE IsOffloadCapable(AUDIO_STREAM_CATEGORY category, BOOL* isOffloadCapable) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetMaxFrameCountForCategory(AUDIO_STREAM_CATEGORY category, BOOL isOffloadEnabled,
                                                                  const WAVEFORMATEX* objectFormat,
                                                                  UINT32* frameCountPerBuffer) = 0;
};

// ---- __uuidof replacement for GCC/Clang -------------------------------------------------------------------------

template <typename T>
struct LeonidaUuidof;

#define LEONIDA_DEFINE_UUIDOF(Type, d1, d2, d3, b0, b1, b2, b3, b4, b5, b6, b7)                     \
    template <>                                                                                      \
    struct LeonidaUuidof<Type> {                                                                     \
        static inline constexpr GUID value = {d1, d2, d3, {b0, b1, b2, b3, b4, b5, b6, b7}};        \
    }

LEONIDA_DEFINE_UUIDOF(IUnknown, 0x00000000, 0x0000, 0x0000, 0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46);
LEONIDA_DEFINE_UUIDOF(IPropertyStore, 0x886D8EEB, 0x8CF2, 0x4446, 0x8D, 0x02, 0xCD, 0xBA, 0x1D, 0xBD, 0xCF, 0x99);
LEONIDA_DEFINE_UUIDOF(IMMEndpoint, 0x1BE09788, 0x6894, 0x4089, 0x85, 0x86, 0x9A, 0x2A, 0x6C, 0x26, 0x5A, 0xC5);
LEONIDA_DEFINE_UUIDOF(IMMDevice, 0xD666063F, 0x1587, 0x4E43, 0x81, 0xF1, 0xB9, 0x48, 0xE8, 0x07, 0x36, 0x3F);
LEONIDA_DEFINE_UUIDOF(IMMDeviceCollection, 0x0BD7A1BE, 0x7A1A, 0x44DB, 0x83, 0x97, 0xCC, 0x53, 0x92, 0x38, 0x7B, 0x5E);
LEONIDA_DEFINE_UUIDOF(IMMNotificationClient, 0x7991EEC9, 0x7E89, 0x4D85, 0x83, 0x90, 0x6C, 0x70, 0x3C, 0xEC, 0x60, 0xC0);
LEONIDA_DEFINE_UUIDOF(IMMDeviceEnumerator, 0xA95664D2, 0x9614, 0x4F35, 0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6);
LEONIDA_DEFINE_UUIDOF(IAudioClient, 0x1CB9AD4C, 0xDBFA, 0x4C32, 0xB1, 0x78, 0xC2, 0xF5, 0x68, 0xA7, 0x03, 0xB2);
LEONIDA_DEFINE_UUIDOF(IAudioClient2, 0x726778CD, 0xF60A, 0x4EDA, 0x82, 0xDE, 0xE4, 0x76, 0x10, 0xCD, 0x78, 0xAA);
LEONIDA_DEFINE_UUIDOF(IAudioClient3, 0x7ED4EE07, 0x8E67, 0x4CD4, 0x8C, 0x1A, 0x2B, 0x7A, 0x59, 0x87, 0xAD, 0x42);
LEONIDA_DEFINE_UUIDOF(IAudioRenderClient, 0xF294ACFC, 0x3146, 0x4483, 0xA7, 0xBF, 0xAD, 0xDC, 0xA7, 0xC2, 0x60, 0xE2);
LEONIDA_DEFINE_UUIDOF(IAudioClock, 0xCD63314F, 0x3FBA, 0x4A1B, 0x81, 0x2C, 0xEF, 0x96, 0x35, 0x87, 0x28, 0xE7);
LEONIDA_DEFINE_UUIDOF(ISimpleAudioVolume, 0x87CE5498, 0x68D6, 0x44E5, 0x92, 0x15, 0x6D, 0xA4, 0x7E, 0xF8, 0x83, 0xD8);
LEONIDA_DEFINE_UUIDOF(IAudioStreamVolume, 0x93014887, 0x242D, 0x4068, 0x8A, 0x15, 0xCF, 0x5E, 0x93, 0xB9, 0x0F, 0xE3);
LEONIDA_DEFINE_UUIDOF(IAudioFormatEnumerator, 0xDCDAA858, 0x895A, 0x4A22, 0xA5, 0xEB, 0x67, 0xBD, 0xA5, 0x06, 0x09, 0x6D);
LEONIDA_DEFINE_UUIDOF(ISpatialAudioObjectBase, 0xCCE0B8F2, 0x8D4D, 0x4EFB, 0xA8, 0xCF, 0x3D, 0x6E, 0xCF, 0x1C, 0x30, 0xE0);
LEONIDA_DEFINE_UUIDOF(ISpatialAudioObject, 0xDDE28967, 0x521B, 0x46E5, 0x8F, 0x00, 0xBD, 0x6F, 0x2B, 0xC8, 0xAB, 0x1D);
LEONIDA_DEFINE_UUIDOF(ISpatialAudioObjectRenderStreamBase, 0xFEA3F643, 0x208C, 0x4A24, 0x9D, 0xE2, 0x49, 0xAC, 0xD7, 0xE0, 0x77, 0xBC);
LEONIDA_DEFINE_UUIDOF(ISpatialAudioObjectRenderStream, 0xBAB5F473, 0xB423, 0x477B, 0x85, 0xF5, 0xB5, 0xA3, 0x32, 0xA0, 0x41, 0x53);
LEONIDA_DEFINE_UUIDOF(ISpatialAudioClient, 0xBBF8E066, 0xAAAA, 0x49BE, 0x9A, 0x4D, 0xFD, 0x2A, 0x85, 0x8E, 0xA2, 0x7F);
LEONIDA_DEFINE_UUIDOF(ISpatialAudioClient2, 0xCAABE452, 0xA66A, 0x4BEE, 0xA9, 0x3E, 0xE3, 0x20, 0x46, 0x3F, 0x6A, 0x53);

#undef LEONIDA_DEFINE_UUIDOF

template <typename T>
inline constexpr const GUID& leonida_uuidof() noexcept {
    return LeonidaUuidof<T>::value;
}

#ifndef __uuidof
#define __uuidof(T) (::leonida_uuidof<T>())
#endif

#endif  // _WIN32
