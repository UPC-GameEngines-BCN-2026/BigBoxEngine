#pragma once

#include <filesystem>
#include <functional>
#include <string>

#include "Editor/EditorWindow.h"
#include "Resources/ModelImporter.h"
#include "Core/EngineContext.h"
#include "Core/EngineInfo.h"

namespace BigBoxEditor
{
    class AssetsWindow : public EditorWindow
    {
    public:
        explicit AssetsWindow(
            std::function<void(const std::string&, const BigBox::ModelImportSettings&)> onImportModel);
        AssetsWindow(const BigBox::EngineContext& context, const BigBox::EngineInfo& info);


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
        bool m_useLibrary = true;

        //Model Import Settings
        float m_globalScale = 1.0f;
        int m_axis = 0;
        bool m_ignoreCameras = false;
        bool m_ignoreLights = false;
        bool m_modelUseLibrary = false;

		void DrawFolderTree(const std::filesystem::path& path);
        void DeleteSelectedAsset();

        std::function<void(const std::string&, const BigBox::ModelImportSettings&)> m_onImportModel;
        
        /*BigBox::EngineContext m_context;
        const BigBox::EngineInfo& m_info;
        ImGuiWindowFlags m_flags = ImGuiWindowFlags_None;*/
    };
}