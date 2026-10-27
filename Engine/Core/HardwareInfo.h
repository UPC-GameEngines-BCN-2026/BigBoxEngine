#pragma once

#include <string>

namespace BigBox
{

    struct CpuInfo
    {
        int logicalCores  = 0;
        int cacheLineSize = 0;   // L1 cache LINE size in bytes (not the cache size)
        int systemRamMB   = 0;
        std::string caps;                // "MMX, SSE, SSE2, ..."
    };

    struct GpuInfo
    {
        std::string vendor;     
        std::string renderer;   
        std::string glVersion;  
        std::string glslVersion;

        // Windows only (DXGI)
        bool hasPciIds       = false;
        unsigned vendorId        = 0;
        unsigned deviceId        = 0;
        std::string adapterName;
        float dedicatedVramMB = 0.0f;
    };

    struct VramInfo
    {
        std::string source;
        float budgetMB = -1.0f;
        float usageMB = -1.0f;
        float availableMB = -1.0f;
        float reservedMB = -1.0f;

        bool IsValid() const { return !source.empty(); }
    };


    class HardwareInfo
    {
    public:
        HardwareInfo() = default;
        ~HardwareInfo();

        HardwareInfo(const HardwareInfo&) = delete;
        HardwareInfo& operator=(const HardwareInfo&) = delete;

        void Init();
        void UpdateVram();

        const CpuInfo&  GetCpu()  const { return m_cpu; }
        const GpuInfo&  GetGpu()  const { return m_gpu; }
        const VramInfo& GetVram() const { return m_vram; }

    private:
        void QueryCpu();
        void QueryGpu();
        bool InitDxgi(unsigned preferredVendorId);

        bool QueryVramDxgi(VramInfo& out) const;
        bool QueryVramNvx(VramInfo& out) const;
        bool QueryVramAti(VramInfo& out) const;

        static bool HasGLExtension(const char* name);

        CpuInfo  m_cpu;
        GpuInfo  m_gpu;
        VramInfo m_vram;

        bool  m_hasNvx      = false;
        bool  m_hasAti      = false;
        void* m_dxgiAdapter = nullptr;
    };

} // namespace BigBox
