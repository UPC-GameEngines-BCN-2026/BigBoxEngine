#include "Editor/Windows/GameWindow.h"

#include <cstdint>
#include <imgui.h>

namespace BigBoxEditor
{
    void GameWindow::DrawContent()
    {
        if (m_scene.GetGameCamera() == nullptr)
        {
            ImGui::TextDisabled("No camera in the scene. Add one from File > Add > Camera");
            return;
        }

        const ImVec2 size = ImGui::GetContentRegionAvail();
        const int width = static_cast<int>(size.x);
        const int height = static_cast<int>(size.y);
        if (width <= 0 || height <= 0)
            return;

        m_framebuffer.Resize(width, height);
        m_framebuffer.Bind();
        m_scene.RenderGame(width, height);
        m_framebuffer.Unbind();

        ImGui::Image((ImTextureID)(intptr_t)m_framebuffer.GetColorTexture(), size, ImVec2(0, 1), ImVec2(1, 0));
    }
}