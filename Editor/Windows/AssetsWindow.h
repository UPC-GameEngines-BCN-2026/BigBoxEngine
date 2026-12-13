#pragma once

#include <filesystem>

#include "Editor/EditorWindow.h"


namespace BigBoxEditor
{
    class AssetsWindow : public EditorWindow
    {
    public:
        AssetsWindow();

    protected:
        void DrawContent() override;

    private:
        std::filesystem::path m_assetsPath;
        std::filesystem::path m_currentPath;
        std::filesystem::path m_selectedAsset;

		void DrawFolderTree(const std::filesystem::path& path);

    };
}