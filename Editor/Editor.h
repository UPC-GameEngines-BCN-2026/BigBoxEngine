#pragma once

#include <memory>
#include <string>
#include <utility>
#include <vector>
#include <mutex>

#include <SDL3/SDL.h>

#include "Core/EngineContext.h"
#include "Core/EngineInfo.h"
#include "Editor/EditorSettings.h"
#include "Editor/EditorWindow.h"
#include "Editor/Selection.h"
#include "Core/Application.h"

namespace BigBoxEditor
{

    class AboutWindow;
    class AssetsWindow;

    // from Assets/Config/help_menu.json
    struct HelpMenuItem
    {
        std::string label;
        std::string url;
        std::string action;
        bool separator = false;
    };

    enum class ImportSource { DragAndDrop, FileDialog };

    class Editor : public BigBox::Layer
    {
    public:

        bool Init(const BigBox::EngineContext& context) override;
        void ProcessEvent(const SDL_Event& event) override;
        void Update() override;
        void Render() override;
        void Shutdown() override;

        bool WantsToQuit() const { return m_wantsToQuit; }
        const BigBox::EngineInfo& GetEngineInfo() const { return m_engineInfo; }


        template <typename T, typename... Args> 
        T* AddWindow(Args&&... args) //we use forwarding references (&&) to perfectly forward the arguments to the constructor of T, preserving their value category (lvalue/rvalue)
        {
            std::unique_ptr<T> window = std::make_unique<T>(std::forward<Args>(args)...); 
            /*
            this combination of Args&& + std::forward<Args>(args)... allows us to create windows of any type derived from EditorWindow,
            with any constructor signature, and store them in the m_windows vector as unique_ptr<EditorWindow> while still returning a raw pointer of the correct type T* to the caller.
           */
            T* ptr = window.get();
            m_windows.push_back(std::move(window));
            return ptr;
        }

    private:
        void DrawMainMenuBar();
        void DrawFileMenu();
        void DrawViewMenu();
        void DrawHelpMenu();
        void DrawSimulationButtons();
        void StopSimulation();
        bool CanUseSceneFiles();
        bool LoadHelpMenu(const char* path);
		void BuildDefaultDockLayout(ImGuiID dockspaceId);
        
        void ImportFile(const std::string& path, ImportSource source);
		
		// File dialog callback
        void OpenFileDialog(); //as of now, this is only used to open a model file, but it could be extended to open other types of files in the future
		void ProcessFileDialogResult();
		
        static void SDLCALL OnFileDialogClosed(void* userdata, const char* const* filelist, int filter);
        
		void OpenSaveSceneDialog();
		void OpenLoadSceneDialog();
		void ProcessSceneDialogResult();
		static void SDLCALL OnSaveSceneDialogClosed(void* userdata, const char* const* filelist, int filter);
		static void SDLCALL OnLoadSceneDialogClosed(void* userdata, const char* const* filelist, int filter);

		std::string m_saveScenePath;
		std::string m_loadScenePath;
		std::string m_assetsFolder;

		void DrawLoadScenePopup();
		std::string m_sceneToLoad;
		bool m_openLoadPopup = false;

		EditorSettings m_settings;

		std::mutex m_dialogMutex;
		std::vector<std::string> m_dialogPaths;
		bool m_dialogCancelled = false;
        std::string m_dialogError;

		//end of file dialog callback

        BigBox::EngineContext m_context;
	    Selection m_selection; //windows references this, therefore it must be declared before the windows vector, so that it is constructed first and destroyed last
        std::vector<std::unique_ptr<EditorWindow>> m_windows;
        std::vector<HelpMenuItem> m_helpItems;
        BigBox::EngineInfo m_engineInfo;
        AboutWindow* m_aboutWindow = nullptr;
        bool m_wantsToQuit = false;
		bool m_dockLayoutBuilt = false;
        AssetsWindow* m_assetsWindow = nullptr;
    };

} // namespace BigBoxEditor
