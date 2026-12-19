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
#include "Editor/Windows/DemoWindow.h"
#include "Editor/Windows/DummyWindow.h"
#include "Editor/Windows/HierarchyWindow.h"
#include "Editor/Windows/InspectorWindow.h"
#include "Editor/Windows/ConsoleWindow.h"
#include "Editor/Windows/AssetsWindow.h"

//engine includes
#include "Core/FileUtils.h"
#include "Primitives/PrimitivesType.h"
#include "Scene/GameObject.h"
#include "Scene/Scene.h"
#include "Core/Log.h"

namespace BigBoxEditor {

    static const char* ENGINE_INFO_PATH = "Data/Config/engine.json";
    static const char* HELP_MENU_PATH   = "Data/Config/help_menu.json";
    static const int   DUMMY_WINDOWS    = 3;

    bool Editor::Init(const BigBox::EngineContext& context, const char* glslVersion)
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
        if (!ImGui_ImplOpenGL3_Init(glslVersion))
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

        AddWindow<ConfigurationWindow>(m_context, m_engineInfo);
        AddWindow<ScreenWindow>(*m_context.scene, m_selection);
	    AddWindow<HierarchyWindow>(*m_context.scene, m_selection);
		AddWindow<InspectorWindow>(m_selection);
        AddWindow<ConsoleWindow>();
        m_assetsWindow = AddWindow<AssetsWindow>(
            [this](const std::string& path, const BigBox::ModelImportSettings& settings)
            {
                BigBox::GameObject* gameObject =
                    m_context.scene->LoadModel(path, settings);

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

        if (event.type == SDL_EVENT_DROP_FILE && event.drop.data != nullptr) {
            if (m_assetsWindow != nullptr)
                m_assetsWindow->ImportDroppedFile(event.drop.data);

            ImportFile(event.drop.data, ImportSource::DragAndDrop);
        }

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

    void Editor::Update()
    {
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();
		ImGuizmo::BeginFrame();
        ProcessFileDialogResult();

        if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_I, ImGuiInputFlags_RouteGlobal))
			OpenFileDialog();


        DrawMainMenuBar();
		ImGuiID dockspaceId = ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport(), ImGuiDockNodeFlags_PassthruCentralNode);

        if (!m_dockLayoutBuilt)
        {
            BuildDefaultDockLayout(dockspaceId);
            m_dockLayoutBuilt = true;
		}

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
            ImGui::EndMainMenuBar();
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
		ImGui::DockBuilderDockWindow("Inspector", rightId);
		ImGui::DockBuilderDockWindow("Configuration", rightId); //opens to the right of inspector
        ImGui::DockBuilderDockWindow("Console", bottomId);

		ImGui::DockBuilderFinish(dockspaceId);
	}


    void Editor::DrawFileMenu()
    {
        if (ImGui::BeginMenu("File"))
        {
            if (ImGui::BeginMenu("Add")) {
                if (ImGui::BeginMenu("New Primitive Object")){
                    for (int i = 0; i < static_cast<int>(BigBox::PrimitiveType::Count); ++i) {
                        const BigBox::PrimitiveType type = static_cast<BigBox::PrimitiveType>(i);
                        if (ImGui::MenuItem(BigBox::PrimitiveTypeToName(type)))
                            m_selection.gameObject = m_context.scene->CreateGameObject(type); //select the newly created object
                    }
                    ImGui::EndMenu();
                }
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
