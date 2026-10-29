#pragma once

#include <string>
#include <utility>
#include <SDL3/SDL.h>

#include <imgui.h>

//engine includes
#include "Core/Log.h"


namespace BigBoxEditor
{

/*

Base class for all editor windows.
The Editor keeps a list of EditorWindow and the View menu is generated from it.

*/
    class EditorWindow
    {
    public:
        explicit EditorWindow(std::string name, bool visible = true, bool listedInViewMenu = true)
            : m_name(std::move(name)), m_visible(visible), m_listedInViewMenu(listedInViewMenu)
        {
        }
        virtual ~EditorWindow() = default; //virtual pointer, because EditorWindow is used in std::unique_ptr<EditorWindow>

        void CheckVisibilityChanged() {
            if (m_visible != m_wasVisible)
                BB_LOG("%s window %s", m_name.c_str(), m_visible ? "opened" : "closed");
            m_wasVisible = m_visible;
        }

        virtual void Draw()
        {
            if (!m_visible)
                return;

            // Parsing &m_visible makes it so that the "X" of the window changes the same bool used by the View menu: both stay always synchronized.
            if (ImGui::Begin(m_name.c_str(), &m_visible, m_flags))
                DrawContent();
            ImGui::End();   // always End to avoid crashing next frame
        }

        virtual void ProcessEvent(const SDL_Event& event) {}

        const std::string& GetName() const { return m_name; }
        void  SetVisible(bool visible) { m_visible = visible; }
        bool  IsVisible() const { return m_visible; }
        bool* GetVisiblePtr() { return &m_visible; }
        bool  IsListedInViewMenu() const { return m_listedInViewMenu; }

    protected:
        virtual void DrawContent() {}

        std::string m_name;       
        bool m_visible;
        bool m_wasVisible;
        bool m_listedInViewMenu;  
        ImGuiWindowFlags m_flags = ImGuiWindowFlags_None;
    };

} // namespace BigBoxEditor
