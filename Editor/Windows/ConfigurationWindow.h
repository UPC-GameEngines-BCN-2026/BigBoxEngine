#pragma once

#include <SDL3/SDL.h>

#include "Core/EngineContext.h"
#include "Core/EngineInfo.h"
#include "Core/HardwareInfo.h"
#include "Editor/EditorWindow.h"

namespace BigBoxEditor
{

    class ConfigurationWindow : public EditorWindow
    {
    public:
        ConfigurationWindow(const BigBox::EngineContext& context, const BigBox::EngineInfo& info);

        void Draw() override;

    protected:
        void DrawContent() override;

    private:
        enum class FullscreenMode { Windowed, Exclusive, Desktop };

        void DrawOptionsMenu();
        void DrawApplicationHeader();
        void DrawWindowHeader();
        void DrawHardwareHeader();

        void ApplyFullscreen(FullscreenMode mode);
        void RestoreDefaults();

        BigBox::EngineContext m_context;
        const BigBox::EngineInfo& m_info;
        BigBox::HardwareInfo m_hardware;

        char m_organizationBuffer[128] = {};
        SDL_DisplayMode m_exclusiveMode = {};
        Uint64 m_lastVramUpdateMs = 0;
    };

} // namespace BigBoxEditor
