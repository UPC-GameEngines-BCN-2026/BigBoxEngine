#pragma once

#include "Editor/EditorWindow.h"
#include "Render/Framebuffer.h"
#include "Scene/Scene.h"

namespace BigBoxEditor
{
    // Shows what the game camera (first GameObject with a Camera component) sees
    class GameWindow : public EditorWindow
    {
    public:
        explicit GameWindow(BigBox::Scene& scene) : EditorWindow("Game"), m_scene(scene) {}

    protected:
        void DrawContent() override;

    private:
        BigBox::Scene& m_scene;
        BigBox::Framebuffer m_framebuffer;
    };
}