#include "Editor/Windows/ConfigurationWindow.h"

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <vector>

#include <imgui.h>

#include "Core/FrameTimer.h"
#include "Core/RenderSettings.h"

namespace BigBoxEditor
{

    namespace
    {
        constexpr int    MAX_FPS_SLIDER   = 240;
        constexpr int    DEFAULT_WIDTH    = 1280;
        constexpr int    DEFAULT_HEIGHT   = 720;
        constexpr int    MIN_WIDTH        = 640;
        constexpr int    MIN_HEIGHT       = 480;
        constexpr float  HISTOGRAM_HEIGHT = 100.0f;
        constexpr Uint64 VRAM_REFRESH_MS  = 500;

        const ImVec4 VALUE_COLOR(1.0f, 1.0f, 0.0f, 1.0f);

        void LabelValue(const char* label, const char* fmt, ...)
        {
            ImGui::TextUnformatted(label);
            ImGui::SameLine();
            va_list args;
            va_start(args, fmt);
            ImGui::TextColoredV(VALUE_COLOR, fmt, args);
            va_end(args);
        }

        void LabelMB(const char* label, float mb)
        {
            if (mb < 0.0f)
                LabelValue(label, "n/a");
            else
                LabelValue(label, "%.1f MB", mb);
        }

        float MaxOf(const std::vector<float>& values)
        {
            return values.empty() ? 0.0f : *std::max_element(values.begin(), values.end());
        }
    }

    ConfigurationWindow::ConfigurationWindow(const BigBox::EngineContext& context, const BigBox::EngineInfo& info) : EditorWindow("Configuration", false), m_context(context), m_info(info)
    {
        m_flags = ImGuiWindowFlags_MenuBar;

        m_hardware.Init();
        m_lastVramUpdateMs = SDL_GetTicks();
    }

    void ConfigurationWindow::Draw()
    {
        if (!m_visible)
            return;

        ImGui::SetNextWindowSize(ImVec2(420.0f, 680.0f), ImGuiCond_FirstUseEver);
        EditorWindow::Draw();
    }

    void ConfigurationWindow::DrawContent()
    {
        DrawOptionsMenu();

        if (ImGui::CollapsingHeader("Application", ImGuiTreeNodeFlags_DefaultOpen))
            DrawApplicationHeader();

        if (ImGui::CollapsingHeader("Window"))
            DrawWindowHeader();

        if (ImGui::CollapsingHeader("Hardware"))
            DrawHardwareHeader();
    }

    void ConfigurationWindow::DrawOptionsMenu()
    {
        if (ImGui::BeginMenuBar())
        {
            if (ImGui::BeginMenu("Options"))
            {
                if (ImGui::MenuItem("Restore defaults"))
                    RestoreDefaults();
                ImGui::EndMenu();
            }
            ImGui::EndMenuBar();
        }
    }

    void ConfigurationWindow::DrawApplicationHeader()
    {
        LabelValue("App Name:", "%s", m_info.name.c_str());
        LabelValue("Organization:", "%s", m_info.organization.c_str());

        BigBox::FrameTimer& timer = *m_context.timer;

        // Max FPS slider
        int maxFps = timer.GetMaxFps();
        if (ImGui::SliderInt("Max FPS", &maxFps, 0, MAX_FPS_SLIDER))
            timer.SetMaxFps(maxFps);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("0 = unlimited");

        if (maxFps == 0)
            LabelValue("Limit Framerate:", "%d (unlimited)", maxFps);
        else
            LabelValue("Limit Framerate:", "%d", maxFps);

        // VSync
        int interval = 0;
        SDL_GL_GetSwapInterval(&interval);
        bool vsync = interval != 0;
        if (ImGui::Checkbox("VSync", &vsync))
            SDL_GL_SetSwapInterval(vsync ? 1 : 0);
        
        const std::vector<float>& fpsLog = timer.GetFpsLog();
        const std::vector<float>& msLog  = timer.GetMsLog();
        if (fpsLog.empty())
            return;

        const float width    = ImGui::GetContentRegionAvail().x;
        const float fpsScale = std::max(100.0f, MaxOf(fpsLog) * 1.1f);
        const float msScale  = std::max(40.0f,  MaxOf(msLog)  * 1.1f);

        char title[32];
        std::snprintf(title, sizeof(title), "Framerate %.1f", fpsLog.back());
        ImGui::PlotHistogram("##framerate", fpsLog.data(), static_cast<int>(fpsLog.size()), 0,
                             title, 0.0f, fpsScale, ImVec2(width, HISTOGRAM_HEIGHT));

        std::snprintf(title, sizeof(title), "Milliseconds %.1f", msLog.back());
        ImGui::PlotHistogram("##milliseconds", msLog.data(), static_cast<int>(msLog.size()), 0,
                             title, 0.0f, msScale, ImVec2(width, HISTOGRAM_HEIGHT));
    }


    void ConfigurationWindow::DrawWindowHeader()
    {
        SDL_Window* window = m_context.window;

        const SDL_WindowFlags     flags   = SDL_GetWindowFlags(window);
        const SDL_DisplayID       display = SDL_GetDisplayForWindow(window);
        const SDL_DisplayMode*    desktop = SDL_GetDesktopDisplayMode(display);
        const SDL_DisplayMode*    current = SDL_GetCurrentDisplayMode(display);

        const bool fullscreen  = (flags & SDL_WINDOW_FULLSCREEN) != 0;
        const bool exclusiveFs = fullscreen && SDL_GetWindowFullscreenMode(window) != nullptr;

        // Brightness
        //ImGui::SliderFloat("Brightness", &m_context.render->brightness, 0.0f, 1.0f);
        /*if (ImGui::IsItemHovered())
            ImGui::SetTooltip("Applied to the rendered image (SDL3 removed OS gamma control).\n"
                              "Will become a post-process shader uniform.");

        it is a scroller, don't know what happened in my head to think it was working. Let's work on it later                      
                              
        */

        // Width / Height
        int width = 0, height = 0;
        SDL_GetWindowSize(window, &width, &height);
        const int maxWidth  = desktop ? desktop->w : 3840;
        const int maxHeight = desktop ? desktop->h : 2160;

        ImGui::BeginDisabled(fullscreen);
        if (ImGui::SliderInt("Width", &width, MIN_WIDTH, maxWidth))
            SDL_SetWindowSize(window, width, height);
        if (ImGui::SliderInt("Height", &height, MIN_HEIGHT, maxHeight))
            SDL_SetWindowSize(window, width, height);
        ImGui::EndDisabled();

        LabelValue("Refresh rate:", "%.0f Hz", current ? current->refresh_rate : 0.0f);

        // Checkboxes
        bool exclusive   = exclusiveFs;
        bool fullDesktop = fullscreen && !exclusiveFs;
        bool resizable   = (flags & SDL_WINDOW_RESIZABLE) != 0;
        bool borderless  = (flags & SDL_WINDOW_BORDERLESS) != 0;

        if (ImGui::Checkbox("Fullscreen", &exclusive))
            ApplyFullscreen(exclusive ? FullscreenMode::Exclusive : FullscreenMode::Windowed);
        ImGui::SameLine();
        ImGui::BeginDisabled(fullscreen);
        if (ImGui::Checkbox("Resizable", &resizable))
            SDL_SetWindowResizable(window, resizable);
        ImGui::EndDisabled();

        ImGui::BeginDisabled(fullscreen);
        if (ImGui::Checkbox("Borderless", &borderless))
            SDL_SetWindowBordered(window, !borderless);
        ImGui::EndDisabled();
        ImGui::SameLine();
        if (ImGui::Checkbox("Full Desktop", &fullDesktop))
            ApplyFullscreen(fullDesktop ? FullscreenMode::Desktop : FullscreenMode::Windowed);
    }

    //borderless fullscreen desktop, exclusive fullscreen.
    void ConfigurationWindow::ApplyFullscreen(FullscreenMode mode)
    {
        SDL_Window* window = m_context.window;

        if (mode == FullscreenMode::Windowed)
        {
            SDL_SetWindowFullscreen(window, false);
            return;
        }

        if (mode == FullscreenMode::Desktop)
        {
            SDL_SetWindowFullscreenMode(window, nullptr);
        }
        else
        {
            const SDL_DisplayID    display = SDL_GetDisplayForWindow(window);
            const SDL_DisplayMode* desktop = SDL_GetDesktopDisplayMode(display);

            if (desktop && SDL_GetClosestFullscreenDisplayMode(display, desktop->w, desktop->h,
                                                               desktop->refresh_rate, false, &m_exclusiveMode))
            {
                SDL_SetWindowFullscreenMode(window, &m_exclusiveMode);
            }
            else
            {
                SDL_Log("No exclusive fullscreen mode found (%s), using desktop fullscreen", SDL_GetError());
                SDL_SetWindowFullscreenMode(window, nullptr);
            }
        }

        if (!SDL_SetWindowFullscreen(window, true))
            SDL_Log("Could not enter fullscreen: %s", SDL_GetError());
    }

    void ConfigurationWindow::RestoreDefaults()
    {
        SDL_Window* window = m_context.window;

        m_context.timer->SetMaxFps(0);
        SDL_GL_SetSwapInterval(1);
        m_context.render->brightness = 1.0f;

        ApplyFullscreen(FullscreenMode::Windowed);
        SDL_SetWindowBordered(window, true);
        SDL_SetWindowResizable(window, true);
        SDL_SetWindowSize(window, DEFAULT_WIDTH, DEFAULT_HEIGHT);
        SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    }


    void ConfigurationWindow::DrawHardwareHeader()
    {
        const Uint64 now = SDL_GetTicks();
        if (now - m_lastVramUpdateMs >= VRAM_REFRESH_MS)
        {
            m_hardware.UpdateVram();
            m_lastVramUpdateMs = now;
        }

        // --- CPU ---
        const BigBox::CpuInfo& cpu = m_hardware.GetCpu();
        LabelValue("CPUs:", "%d (Cache line: %d bytes)", cpu.logicalCores, cpu.cacheLineSize);
        LabelValue("System RAM:", "%.1f GB", static_cast<float>(cpu.systemRamMB) / 1024.0f);

        ImGui::TextUnformatted("Caps:");
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, VALUE_COLOR);
        ImGui::TextWrapped("%s", cpu.caps.c_str());
        ImGui::PopStyleColor();

        ImGui::Separator();

        // --- GPU ---
        const BigBox::GpuInfo& gpu = m_hardware.GetGpu();
        if (gpu.hasPciIds)
            LabelValue("GPU:", "vendor %u (0x%04X) device %u (0x%04X)",
                       gpu.vendorId, gpu.vendorId, gpu.deviceId, gpu.deviceId);
        LabelValue("Brand:", "%s", gpu.renderer.c_str());
        LabelValue("Vendor:", "%s", gpu.vendor.c_str());
        LabelValue("OpenGL:", "%s", gpu.glVersion.c_str());
        LabelValue("GLSL:", "%s", gpu.glslVersion.c_str());
        if (gpu.dedicatedVramMB > 0.0f)
            LabelMB("VRAM Total:", gpu.dedicatedVramMB);

        // --- VRAM usage ---
        const BigBox::VramInfo& vram = m_hardware.GetVram();
        if (!vram.IsValid())
        {
            ImGui::TextDisabled("VRAM usage not available on this GPU/driver");
            return;
        }

        LabelMB("VRAM Budget:",    vram.budgetMB);
        LabelMB("VRAM Usage:",     vram.usageMB);
        LabelMB("VRAM Available:", vram.availableMB);
        LabelMB("VRAM Reserved:",  vram.reservedMB);
        ImGui::TextDisabled("Source: %s", vram.source.c_str());
    }

} // namespace BigBoxEditor
