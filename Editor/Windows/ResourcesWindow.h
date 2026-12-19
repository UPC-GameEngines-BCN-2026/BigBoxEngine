#pragma once
#include "Editor/EditorWindow.h"

namespace BigBoxEditor {
    class ResourcesWindow : public EditorWindow {
    public:
        ResourcesWindow() : EditorWindow("Resources") {}
    protected:
        void DrawContent() override;
    };
}