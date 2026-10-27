#include "Core/HardwareInfo.h"

// windows.h must come BEFORE glad.h, otherwise APIENTRY gets redefined (warning C4005)
#ifdef _WIN32
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
    #include <dxgi1_4.h>
#endif

#include <glad/glad.h>
#include <SDL3/SDL.h>

#include <algorithm>
#include <cctype>
#include <cstring>

namespace BigBox
{

    #ifndef GL_GPU_MEMORY_INFO_DEDICATED_VIDMEM_NVX
        #define GL_GPU_MEMORY_INFO_DEDICATED_VIDMEM_NVX         0x9047
    #endif
    #ifndef GL_GPU_MEMORY_INFO_TOTAL_AVAILABLE_MEMORY_NVX
        #define GL_GPU_MEMORY_INFO_TOTAL_AVAILABLE_MEMORY_NVX   0x9048
    #endif
    #ifndef GL_GPU_MEMORY_INFO_CURRENT_AVAILABLE_VIDMEM_NVX
        #define GL_GPU_MEMORY_INFO_CURRENT_AVAILABLE_VIDMEM_NVX 0x9049
    #endif
    #ifndef GL_TEXTURE_FREE_MEMORY_ATI
        #define GL_TEXTURE_FREE_MEMORY_ATI                      0x87FC
    #endif

    namespace
    {
        constexpr unsigned VENDOR_NVIDIA = 0x10DE;
        constexpr unsigned VENDOR_AMD    = 0x1002;
        constexpr unsigned VENDOR_INTEL  = 0x8086;

        std::string GLString(GLenum name)
        {
            const GLubyte* value = glGetString(name);
            return value ? reinterpret_cast<const char*>(value) : "unknown";
        }

        std::string ToLower(std::string text)
        {
            std::transform(text.begin(), text.end(), text.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return text;
        }

        // Guess the PCI vendor id from the GL_VENDOR string, to pick the right DXGI adapter
        unsigned VendorIdFromGLVendor(const std::string& glVendor)
        {
            const std::string v = ToLower(glVendor);
            if (v.find("nvidia") != std::string::npos)          return VENDOR_NVIDIA;
            if (v.find("intel") != std::string::npos)           return VENDOR_INTEL;
            if (v.find("amd") != std::string::npos ||
                v.find("ati technologies") != std::string::npos) return VENDOR_AMD;
            return 0;
        }

        constexpr float BYTES_TO_MB = 1.0f / (1024.0f * 1024.0f);
        constexpr float KB_TO_MB    = 1.0f / 1024.0f;
    }

    HardwareInfo::~HardwareInfo()
    {
    #ifdef _WIN32
        if (m_dxgiAdapter)
        {
            static_cast<IDXGIAdapter3*>(m_dxgiAdapter)->Release();
            m_dxgiAdapter = nullptr;
        }
    #endif
    }

    void HardwareInfo::Init()
    {
        QueryCpu();
        QueryGpu();
        UpdateVram();

        SDL_Log("Hardware: %d logical CPUs, %d MB RAM, GPU '%s', VRAM source: %s",
                m_cpu.logicalCores, m_cpu.systemRamMB, m_gpu.renderer.c_str(),
                m_vram.IsValid() ? m_vram.source.c_str() : "none");
    }

    void HardwareInfo::QueryCpu()
    {
        m_cpu.logicalCores  = SDL_GetNumLogicalCPUCores();
        m_cpu.cacheLineSize = SDL_GetCPUCacheLineSize();
        m_cpu.systemRamMB   = SDL_GetSystemRAM();

        struct Cap { const char* name; bool present; };
        const Cap caps[] =
        {
            { "MMX",     SDL_HasMMX()     },
            { "SSE",     SDL_HasSSE()     },
            { "SSE2",    SDL_HasSSE2()    },
            { "SSE3",    SDL_HasSSE3()    },
            { "SSE41",   SDL_HasSSE41()   },
            { "SSE42",   SDL_HasSSE42()   },
            { "AVX",     SDL_HasAVX()     },
            { "AVX2",    SDL_HasAVX2()    },
            { "AVX512F", SDL_HasAVX512F() },
            { "NEON",    SDL_HasNEON()    },
            { "ARMSIMD", SDL_HasARMSIMD() },
            { "AltiVec", SDL_HasAltiVec() },
        };

        m_cpu.caps.clear();
        for (const Cap& cap : caps)
        {
            if (!cap.present)
                continue;
            if (!m_cpu.caps.empty())
                m_cpu.caps += ", ";
            m_cpu.caps += cap.name;
        }
        if (m_cpu.caps.empty())
            m_cpu.caps = "none detected";
    }


    void HardwareInfo::QueryGpu()
    {
        m_gpu.vendor      = GLString(GL_VENDOR);
        m_gpu.renderer    = GLString(GL_RENDERER);
        m_gpu.glVersion   = GLString(GL_VERSION);
        m_gpu.glslVersion = GLString(GL_SHADING_LANGUAGE_VERSION);

        m_hasNvx = HasGLExtension("GL_NVX_gpu_memory_info");
        m_hasAti = HasGLExtension("GL_ATI_meminfo");

        InitDxgi(VendorIdFromGLVendor(m_gpu.vendor));
    }

    bool HardwareInfo::HasGLExtension(const char* name)
    {
        GLint count = 0;
        glGetIntegerv(GL_NUM_EXTENSIONS, &count);
        for (GLint i = 0; i < count; ++i)
        {
            const GLubyte* ext = glGetStringi(GL_EXTENSIONS, static_cast<GLuint>(i));
            if (ext && std::strcmp(reinterpret_cast<const char*>(ext), name) == 0)
                return true;
        }
        return false;
    }

    bool HardwareInfo::InitDxgi(unsigned preferredVendorId)
    {
    #ifdef _WIN32
        IDXGIFactory4* factory = nullptr;
        if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))))
        {
            SDL_Log("DXGI: could not create factory");
            return false;
        }

        IDXGIAdapter1*     chosen        = nullptr;
        DXGI_ADAPTER_DESC1 chosenDesc    = {};
        bool               chosenMatches = false;

        for (UINT i = 0; ; ++i)
        {
            IDXGIAdapter1* adapter = nullptr;
            if (FAILED(factory->EnumAdapters1(i, &adapter)))
                break;

            DXGI_ADAPTER_DESC1 desc = {};
            adapter->GetDesc1(&desc);

            const bool isSoftware = (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) != 0;
            const bool matches    = preferredVendorId != 0 && desc.VendorId == preferredVendorId;

            bool better = false;
            if (!isSoftware)
            {
                if (chosen == nullptr)            better = true;
                else if (matches != chosenMatches) better = matches;
                else                               better = desc.DedicatedVideoMemory > chosenDesc.DedicatedVideoMemory;
            }

            if (better)
            {
                if (chosen)
                    chosen->Release();
                chosen        = adapter;
                chosenDesc    = desc;
                chosenMatches = matches;
            }
            else
            {
                adapter->Release();
            }
        }
        factory->Release();

        if (chosen == nullptr)
            return false;

        m_gpu.hasPciIds       = true;
        m_gpu.vendorId        = chosenDesc.VendorId;
        m_gpu.deviceId        = chosenDesc.DeviceId;
        m_gpu.dedicatedVramMB = static_cast<float>(chosenDesc.DedicatedVideoMemory) * BYTES_TO_MB;

        char name[256] = {};
        WideCharToMultiByte(CP_UTF8, 0, chosenDesc.Description, -1, name, sizeof(name), nullptr, nullptr);
        m_gpu.adapterName = name;

        IDXGIAdapter3* adapter3 = nullptr;
        const HRESULT hr = chosen->QueryInterface(IID_PPV_ARGS(&adapter3));
        chosen->Release();

        if (FAILED(hr))
        {
            SDL_Log("DXGI: IDXGIAdapter3 not available, VRAM usage will use GL extensions");
            return false;
        }

        m_dxgiAdapter = adapter3;
        return true;
    #else
        (void)preferredVendorId;
        return false;
    #endif
    }

    void HardwareInfo::UpdateVram()
    {
        VramInfo info;
        if (QueryVramDxgi(info) || QueryVramNvx(info) || QueryVramAti(info))
            m_vram = info;
        else
            m_vram = VramInfo{};
    }

    bool HardwareInfo::QueryVramDxgi(VramInfo& out) const
    {
    #ifdef _WIN32
        if (m_dxgiAdapter == nullptr)
            return false;

        DXGI_QUERY_VIDEO_MEMORY_INFO info = {};
        IDXGIAdapter3* adapter = static_cast<IDXGIAdapter3*>(m_dxgiAdapter);
        if (FAILED(adapter->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &info)))
            return false;

        out.source      = "DXGI";
        out.budgetMB    = static_cast<float>(info.Budget)                  * BYTES_TO_MB;
        out.usageMB     = static_cast<float>(info.CurrentUsage)            * BYTES_TO_MB;
        out.availableMB = static_cast<float>(info.AvailableForReservation) * BYTES_TO_MB;
        out.reservedMB  = static_cast<float>(info.CurrentReservation)      * BYTES_TO_MB;
        return true;
    #else
        (void)out;
        return false;
    #endif
    }

    bool HardwareInfo::QueryVramNvx(VramInfo& out) const
    {
        if (!m_hasNvx)
            return false;

        GLint totalAvailableKB   = 0;
        GLint currentAvailableKB = 0;
        glGetIntegerv(GL_GPU_MEMORY_INFO_TOTAL_AVAILABLE_MEMORY_NVX,   &totalAvailableKB);
        glGetIntegerv(GL_GPU_MEMORY_INFO_CURRENT_AVAILABLE_VIDMEM_NVX, &currentAvailableKB);

        out.source      = "GL_NVX_gpu_memory_info";
        out.budgetMB    = static_cast<float>(totalAvailableKB) * KB_TO_MB;
        out.availableMB = static_cast<float>(currentAvailableKB) * KB_TO_MB;
        out.usageMB     = static_cast<float>(totalAvailableKB - currentAvailableKB) * KB_TO_MB;
        out.reservedMB  = -1.0f;
        return true;
    }

    bool HardwareInfo::QueryVramAti(VramInfo& out) const
    {
        if (!m_hasAti)
            return false;

        GLint info[4] = {};
        glGetIntegerv(GL_TEXTURE_FREE_MEMORY_ATI, info);

        out.source      = "GL_ATI_meminfo";
        out.availableMB = static_cast<float>(info[0]) * KB_TO_MB;
        return true;
    }

} // namespace BigBox
