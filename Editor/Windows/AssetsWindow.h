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

        //Texture import settings
		int m_minFilter = 5;
        int m_magFilter = 1;
        int m_wrapMode = 0;

        bool m_flipX = false;
        bool m_flipY = false;

		void DrawFolderTree(const std::filesystem::path& path);

    };
}