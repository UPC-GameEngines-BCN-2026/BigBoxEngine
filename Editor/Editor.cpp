#include "Editor/Editor.h"

#include <imgui.h>
#include <ImGuizmo.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_opengl3.h>
#include <imgui_internal.h>

#include "Core/JsonUtils.h"
#include "Editor/Windows/AboutWindow.h"
#include "Editor/Windows/ConfigurationWindow.h"
#include "Editor/Windows/ScreenWindow.h"
#include "Editor/Windows/HierarchyWindow.h"
#include "Editor/Windows/InspectorWindow.h"
#include "Editor/Windows/ConsoleWindow.h"
#include "Editor/Windows/AssetsWindow.h"
#include "Editor/Windows/GameWindow.h"


//engine includes
#include "Core/FileUtils.h"
#include "Primitives/PrimitivesType.h"
#include "Scene/GameObject.h"
#include "Scene/Scene.h"
#include "Scene/SceneSerializer.h"
#include "Core/Simulation.h"
#include "Core/Log.h"

namespace BigBoxEditor {

    static const char* ENGINE_INFO_PATH = "Assets/Config/engine.json";
    static const char* HELP_MENU_PATH   = "Assets/Config/help_menu.json";
    static const int   DUMMY_WINDOWS    = 3;

    static const char* SETTINGS_PATH    = "Settings/editor.json";

    static const SDL_DialogFileFilter SCENE_FILTERS[] = {
        { "Scene Files", "scene" }
    };

    bool Editor::Init(const BigBox::EngineContext& context)
    {
        m_context = context;

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();

        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

        ImGui::StyleColorsDark();

        if (!ImGui_ImplSDL3_InitForOpenGL(m_context.window, m_context.glContext))
            return false;
        if (!ImGui_ImplOpenGL3_Init(BigBox::Application::GLSL_VERSION))
            return false;
        BB_LOG("ImGui %s initialised (SDL3 + OpenGL3 backends)", IMGUI_VERSION);

        if (!BigBox::LoadEngineInfo(ENGINE_INFO_PATH, m_engineInfo))
            BB_LOG("Using default engine information");
        SDL_SetWindowTitle(m_context.window, m_engineInfo.name.c_str());

        if (!LoadHelpMenu(HELP_MENU_PATH))
        {
            HelpMenuItem about;
            about.label = "About";
            about.action = "about";
            m_helpItems.push_back(about);
        }

        char* currentFolder = SDL_GetCurrentDirectory();
        if (currentFolder != nullptr)
        {
            m_assetsFolder = std::string(currentFolder) + "Assets" + currentFolder[SDL_strlen(currentFolder) - 1];
            SDL_free(currentFolder);
        }

        if (m_settings.Load(SETTINGS_PATH))
            m_settings.Apply(m_context);

        AddWindow<ConfigurationWindow>(m_context, m_engineInfo);
        AddWindow<ScreenWindow>(*m_context.scene, m_selection);
        AddWindow<GameWindow>(*m_context.scene);
	    AddWindow<HierarchyWindow>(*m_context.scene, m_selection);
		AddWindow<InspectorWindow>(m_selection);
        AddWindow<ConsoleWindow>();
        AddWindow<AssetsWindow>(
            [this](const std::string& path, const BigBox::ModelImportSettings& settings)
            {
                BigBox::GameObject* gameObject =
                    m_context.scene->LoadModel(path, false, settings);

                if (gameObject != nullptr)
                    m_selection.gameObject = gameObject;
                else
                    BB_ERROR("Failed to load model '%s'",
                        BigBox::FileUtils::GetFileName(path).c_str());
            });
        m_aboutWindow = AddWindow<AboutWindow>(m_engineInfo);

        //AddWindow<DemoWindow>();
        /*for (int i = 1; i <= DUMMY_WINDOWS; ++i)
            AddWindow<DummyWindow>("Dummy Window " + std::to_string(i));
        */

        SDL_Log("Editor initialised with %d windows", static_cast<int>(m_windows.size()));
        return true;
    }

    bool Editor::LoadHelpMenu(const char* path)
    {
        nlohmann::json j;
        if (!BigBox::JsonUtils::LoadJsonFile(path, j))
            return false;

        auto items = j.find("items");
        if (items == j.end() || !items->is_array())
        {
            SDL_Log("'%s' does not have an array \"items\"", path);
            return false;
        }

        for (const auto& entry : *items)
        {
            HelpMenuItem item;
            item.separator = BigBox::JsonUtils::GetBool(entry, "separator");
            item.label     = BigBox::JsonUtils::GetString(entry, "label");
            item.url       = BigBox::JsonUtils::GetString(entry, "url");
            item.action    = BigBox::JsonUtils::GetString(entry, "action");

            if (!item.separator && item.label.empty())
                continue; // skip invalid entries

            m_helpItems.push_back(item);
        }

        SDL_Log("Help menu loaded: %d entries", static_cast<int>(m_helpItems.size()));
        return true;
    }

    void Editor::ProcessEvent(const SDL_Event& event)
    {
        ImGui_ImplSDL3_ProcessEvent(&event);

        if (event.type == SDL_EVENT_DROP_FILE && event.drop.data != nullptr)
            ImportFile(event.drop.data, ImportSource::DragAndDrop);

        for (auto& m_windows : m_windows)
        {
            m_windows->ProcessEvent(event);
        }
    }

    void Editor::ImportFile(const std::string& path, ImportSource import)
    {
        const std::string extension = BigBox::FileUtils::GetExtension(path);
		const char* sourceName = (import == ImportSource::DragAndDrop) ? "drag-and-drop" : "file dialog";
        BB_LOG("File imported (%s): '%s'", sourceName, path.c_str());

        if (extension == "fbx")
        {
            BigBox::GameObject* gameObject = m_context.scene->LoadModel(path);
            if (gameObject != nullptr)
                m_selection.gameObject = gameObject;
            else
				BB_ERROR("Failed to load model '%s'", BigBox::FileUtils::GetFileName(path).c_str());
        }
        else if (extension == "png" || extension == "jpg" || extension == "jpeg" || extension == "dds")
        {
            if (m_selection.gameObject == nullptr)
            {
                BB_WARN("Texture '%s' ignored. Select a GameObject first", BigBox::FileUtils::GetFileName(path).c_str());
                return;
            }
            m_context.scene->ApplyTexture(*m_selection.gameObject, path);
        }
        else
        {
            BB_WARN("Unsupported file type '.%s' (supported: .fbx, .png, .jpg, .jpeg, .dds)", extension.c_str());
        }
    }

    void Editor::OpenFileDialog()
    {
        static const SDL_DialogFileFilter filters[] = {
            { "Model Files", "fbx" }/*,
            { "Texture Files", "png;jpg;jpeg;dds" }*/
		};

		BB_LOG("Opening file dialog to import a model file");
		SDL_ShowOpenFileDialog(OnFileDialogClosed, this, m_context.window, filters, 1, nullptr, false);
	}

    void SDLCALL Editor::OnFileDialogClosed(void* userdata, const char* const* filelist, int filter)
    {
        Editor* editor = static_cast<Editor*>(userdata);
		std::lock_guard<std::mutex> lock(editor->m_dialogMutex);

        if (filelist == nullptr) {
			editor->m_dialogError = SDL_GetError();
        }
        else if (filelist[0] == nullptr) {
            editor->m_dialogCancelled = true;
        }
        else {
            for (int i = 0; filelist[i] != nullptr; ++i)
                editor->m_dialogPaths.push_back(filelist[i]);
        }
	}

    void Editor::ProcessFileDialogResult() {
		std::vector<std::string> paths;
        bool cancelled;
		std::string error;
        {
			std::lock_guard<std::mutex> lock(m_dialogMutex);
            paths = std::move(m_dialogPaths);
			cancelled = m_dialogCancelled;
			m_dialogCancelled = false;
			error.swap(m_dialogError);
        }

        if (!error.empty()) {
            BB_ERROR("File dialog error: %s", error.c_str());
        }
        if (cancelled) {
            BB_LOG("File dialog cancelled");
        }
        for (const std::string& path : paths) {
            if (BigBox::FileUtils::GetExtension(path) != "fbx") {
                BB_WARN("File dialog: unsupported file type '%s' (only .fbx is supported)", path.c_str());
                continue;
			}
            ImportFile(path, ImportSource::FileDialog);
		}

    }

    bool Editor::CanUseSceneFiles()
    {
        if (m_context.simulation->IsStopped() == false)
        {
            BB_WARN("Stop the simulation before saving or loading a scene");
            return false;
        }
        return true;
    }

    void Editor::OpenSaveSceneDialog()
    {
        if (CanUseSceneFiles() == false)
            return;

        SDL_ShowSaveFileDialog(OnSaveSceneDialogClosed, this, m_context.window, SCENE_FILTERS, 1, m_assetsFolder.c_str());
    }

    void Editor::OpenLoadSceneDialog()
    {
        if (CanUseSceneFiles() == false)
            return;

        SDL_ShowOpenFileDialog(OnLoadSceneDialogClosed, this, m_context.window, SCENE_FILTERS, 1, m_assetsFolder.c_str(), false);
    }

    void SDLCALL Editor::OnSaveSceneDialogClosed(void* userdata, const char* const* filelist, int filter)
    {
        Editor* editor = static_cast<Editor*>(userdata);
        std::lock_guard<std::mutex> lock(editor->m_dialogMutex);

        if (filelist == nullptr)
            editor->m_dialogError = SDL_GetError();
        else if (filelist[0] == nullptr)
            editor->m_dialogCancelled = true;
        else
            editor->m_saveScenePath = filelist[0];
    }

    void SDLCALL Editor::OnLoadSceneDialogClosed(void* userdata, const char* const* filelist, int filter)
    {
        Editor* editor = static_cast<Editor*>(userdata);
        std::lock_guard<std::mutex> lock(editor->m_dialogMutex);

        if (filelist == nullptr)
            editor->m_dialogError = SDL_GetError();
        else if (filelist[0] == nullptr)
            editor->m_dialogCancelled = true;
        else
            editor->m_loadScenePath = filelist[0];
    }

    void Editor::ProcessSceneDialogResult()
    {
        std::string savePath;
        std::string loadPath;
        {
            std::lock_guard<std::mutex> lock(m_dialogMutex);
            savePath = m_saveScenePath;
            loadPath = m_loadScenePath;
            m_saveScenePath = "";
            m_loadScenePath = "";
        }

        if (savePath == "" && loadPath == "")
            return;
        if (CanUseSceneFiles() == false)
            return;

        if (savePath != "")
        {
            bool canSave = true;
            if (BigBox::FileUtils::GetExtension(savePath) != "scene")
            {
                savePath = savePath + ".scene";
                if (BigBox::FileUtils::FileExists(savePath) == true)
                {
                    BB_WARN("'%s' already exists, select it in the dialog to overwrite it", savePath.c_str());
                    canSave = false;
                }
            }
            if (canSave == true)
                BigBox::SceneSerializer::SaveScene(*m_context.scene, savePath);
        }

        if (loadPath != "")
        {
            m_sceneToLoad = loadPath;
            m_openLoadPopup = true;
        }
    }

    void Editor::DrawLoadScenePopup()
    {
        if (m_openLoadPopup == true)
        {
            ImGui::OpenPopup("Load Scene");
            m_openLoadPopup = false;
        }

        ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        if (ImGui::BeginPopupModal("Load Scene", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::Text("Load '%s'?", BigBox::FileUtils::GetFileName(m_sceneToLoad).c_str());
            ImGui::Text("The current scene will be discarded. Changes that are not saved will be lost.");
            ImGui::Separator();

            if (ImGui::Button("Load", ImVec2(120.0f, 0.0f)))
            {
                if (BigBox::SceneSerializer::LoadScene(*m_context.scene, m_sceneToLoad))
                {
                    m_selection.gameObject = nullptr;
                    ImGui::ClearDragDrop();
                }
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel", ImVec2(120.0f, 0.0f)))
                ImGui::CloseCurrentPopup();

            ImGui::EndPopup();
        }
    }

    void Editor::Update()
    {
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();
		ImGuizmo::BeginFrame();
        ProcessFileDialogResult();
        ProcessSceneDialogResult();

        if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_I, ImGuiInputFlags_RouteGlobal))
			OpenFileDialog();
        if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_S, ImGuiInputFlags_RouteGlobal))
            OpenSaveSceneDialog();
        if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_O, ImGuiInputFlags_RouteGlobal))
            OpenLoadSceneDialog();


        DrawMainMenuBar();
		ImGuiID dockspaceId = ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport(), ImGuiDockNodeFlags_PassthruCentralNode);

        if (!m_dockLayoutBuilt)
        {
            BuildDefaultDockLayout(dockspaceId);
            m_dockLayoutBuilt = true;
		}

        DrawLoadScenePopup();

        for (auto& window : m_windows) {
            window->Draw();
            window->CheckVisibilityChanged();
        }

        ImGui::Render();
    }

    void Editor::Render()
    {
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    }

    void Editor::Shutdown()
    {
        m_settings.ReadFrom(m_context);
        m_settings.Save(SETTINGS_PATH);

        m_windows.clear();   // destroys ConfigurationWindow -> releases the DXGI adapter
        m_aboutWindow = nullptr;

        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplSDL3_Shutdown();
        ImGui::DestroyContext();
    }

    void Editor::DrawMainMenuBar()
    {
        if (ImGui::BeginMainMenuBar())
        {
            DrawFileMenu();
            DrawViewMenu();
            DrawHelpMenu();
            DrawSimulationButtons();
            ImGui::EndMainMenuBar();
        }
    }

    void Editor::DrawSimulationButtons()
    {
        BigBox::Simulation& simulation = *m_context.simulation;
        const BigBox::SimulationState state = simulation.GetState();

        bool stopped = false;
        bool playing = false;
        bool paused = false;
        if (state == BigBox::SimulationState::Stopped)
            stopped = true;
        else if (state == BigBox::SimulationState::Playing)
            playing = true;
        else
            paused = true;

        ImGui::SetCursorPosX(ImGui::GetWindowWidth() * 0.5f - 100.0f);

        bool startClicked = false;
        bool pauseClicked = false;
        bool stopClicked = false;

        ImGui::BeginDisabled(playing);
        startClicked = ImGui::Button(paused ? "Resume###Start" : "Start###Start", ImVec2(60.0f, 0.0f));
        ImGui::EndDisabled();

        ImGui::BeginDisabled(playing == false);
        pauseClicked = ImGui::Button("Pause", ImVec2(60.0f, 0.0f));
        ImGui::EndDisabled();

        ImGui::BeginDisabled(stopped);
        stopClicked = ImGui::Button("Stop", ImVec2(60.0f, 0.0f));
        ImGui::EndDisabled();

        if (playing == true)
            ImGui::TextColored(ImVec4(0.3f, 0.9f, 0.3f, 1.0f), "Playing %.2f s", simulation.GetTime());
        if (paused == true)
            ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.2f, 1.0f), "Paused %.2f s", simulation.GetTime());

        if (startClicked == true)
            simulation.Start();
        if (pauseClicked == true)
            simulation.Pause();
        if (stopClicked == true)
            StopSimulation();
    }

    void Editor::StopSimulation()
    {
        unsigned int selectedUID = 0;
        if (m_selection.gameObject != nullptr)
            selectedUID = m_selection.gameObject->GetUID();

        m_selection.gameObject = nullptr;
        ImGui::ClearDragDrop();
        m_context.simulation->Stop();

        const auto& gameObjects = m_context.scene->GetGameObjects();
        for (int i = 0; i < gameObjects.size(); i++)
        {
            if (gameObjects[i]->GetUID() == selectedUID)
                m_selection.gameObject = gameObjects[i].get();
        }
    }

    void Editor::BuildDefaultDockLayout(ImGuiID dockspaceId)
    {
		//if imgui already has a saved layout, we don't want to override it
		ImGuiDockNode* node = ImGui::DockBuilderGetNode(dockspaceId);
        if (node != nullptr && node->IsSplitNode())
			return;

		ImGui::DockBuilderRemoveNode(dockspaceId);
		ImGui::DockBuilderAddNode(dockspaceId, ImGuiDockNodeFlags_DockSpace);
		ImGui::DockBuilderSetNodeSize(dockspaceId, ImGui::GetMainViewport()->WorkSize);

		ImGuiID centerId    = dockspaceId;
		ImGuiID leftId      = ImGui::DockBuilderSplitNode(centerId, ImGuiDir_Left, 0.20f, nullptr, &centerId);
		ImGuiID rightId     = ImGui::DockBuilderSplitNode(centerId, ImGuiDir_Right, 0.25f, nullptr, &centerId);
        ImGuiID bottomId = ImGui::DockBuilderSplitNode(centerId, ImGuiDir_Down, 0.25f, nullptr, &centerId);

		ImGui::DockBuilderDockWindow("Hierarchy", leftId);
		ImGui::DockBuilderDockWindow("Screen", centerId);
        ImGui::DockBuilderDockWindow("Game", centerId);
		ImGui::DockBuilderDockWindow("Inspector", rightId);
		ImGui::DockBuilderDockWindow("Configuration", rightId); //opens to the right of inspector
        ImGui::DockBuilderDockWindow("Console", bottomId);
        ImGui::DockBuilderDockWindow("Assets", bottomId);

		ImGui::DockBuilderFinish(dockspaceId);
	}


    void Editor::DrawFileMenu()
    {
        if (ImGui::BeginMenu("File"))
        {
            if (ImGui::MenuItem("Save Scene", "Ctrl+S"))
                OpenSaveSceneDialog();
            if (ImGui::MenuItem("Load Scene", "Ctrl+O"))
                OpenLoadSceneDialog();
            ImGui::Separator();

            if (ImGui::BeginMenu("Add")) {
                if (ImGui::BeginMenu("New Primitive Object")){
                    for (int i = 0; i < static_cast<int>(BigBox::PrimitiveType::Count); ++i) {
                        const BigBox::PrimitiveType type = static_cast<BigBox::PrimitiveType>(i);
                        if (ImGui::MenuItem(BigBox::PrimitiveTypeToName(type)))
                            m_selection.gameObject = m_context.scene->CreateGameObject(type); //select the newly created object
                    }
                    ImGui::EndMenu();
                }
                if (ImGui::MenuItem("Create Empty"))
                    m_selection.gameObject = m_context.scene->CreateEmpty();
                if (ImGui::MenuItem("Create Empty Child", nullptr, false, m_selection.gameObject != nullptr))
                    m_selection.gameObject = m_context.scene->CreateEmpty(m_selection.gameObject);
                ImGui::Separator();
                if (ImGui::MenuItem("Camera"))
                    m_selection.gameObject = m_context.scene->CreateCamera();
                if (ImGui::MenuItem("Import Model (.fbx)", "Ctrl+I"))
					OpenFileDialog();
			    ImGui::EndMenu();
            }



            if (ImGui::MenuItem("Exit", "Alt+F4"))
                m_wantsToQuit = true;
            ImGui::EndMenu();
        }
    }

    void Editor::DrawViewMenu()
    {
        if (ImGui::BeginMenu("View"))
        {
            for (auto& window : m_windows)
            {
                if (window->IsListedInViewMenu())
                    ImGui::MenuItem(window->GetName().c_str(), nullptr, window->GetVisiblePtr());
            }

            ImGui::Separator();
            if (ImGui::MenuItem("Show all"))
                for (auto& window : m_windows)
                    if (window->IsListedInViewMenu()) window->SetVisible(true);
            if (ImGui::MenuItem("Hide all"))
                for (auto& window : m_windows)
                    if (window->IsListedInViewMenu()) window->SetVisible(false);

            ImGui::EndMenu();
        }
    }

    void Editor::DrawHelpMenu()
    {
        if (ImGui::BeginMenu("Help"))
        {
            for (const HelpMenuItem& item : m_helpItems)
            {
                if (item.separator)
                {
                    ImGui::Separator();
                    continue;
                }

                if (ImGui::MenuItem(item.label.c_str()))
                {
                    if (item.action == "about")
                    {
                        if (m_aboutWindow)
                            m_aboutWindow->SetVisible(true);
                    }
                    else if (!item.url.empty())
                    {
                        if (!SDL_OpenURL(item.url.c_str()))
                            SDL_Log("Could not open '%s': %s", item.url.c_str(), SDL_GetError());
                    }
                    else if (!item.action.empty())
                    {
                        SDL_Log("Unknown Help action: '%s'", item.action.c_str());
                    }
                }
            }
            ImGui::EndMenu();
        }
    }

} // namespace BigBoxEditor
