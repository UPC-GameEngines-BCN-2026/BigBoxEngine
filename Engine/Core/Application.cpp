#include "Core/Application.h"

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <nlohmann/json.hpp>


#include "Render/Texture.h"
#include "Resources/ModelImporter.h"
#include "Scene/Scene.h"
#include "Core/Log.h"
#include "Core/Simulation.h"
#include <filesystem>

#ifndef BIGBOX_PROJECT_ROOT
#define BIGBOX_PROJECT_ROOT "."
#endif

namespace BigBox
{

    Application::Application() = default;

    Application::~Application()
    {
        Shutdown();
    }

    bool Application::Init(const char* title, int width, int height)
    {
        if (!SDL_Init(SDL_INIT_VIDEO))
        {
            BB_ERROR("SDL_Init error: %s", SDL_GetError());
            return false;
        }

        const char* basePath = SDL_GetBasePath();

        if (basePath == nullptr)
        {
            BB_ERROR("Could not obtain executable path");
            SDL_Quit();
            return false;
        }

        std::filesystem::current_path(basePath);
        SDL_free(const_cast<char*>(basePath));

        std::error_code error;
        std::filesystem::path libraryPath =
            std::filesystem::path() / "Library";

        std::filesystem::create_directories(libraryPath, error);

        if (error)
        {
            BB_ERROR("Could not create Library folder: %s",
                error.message().c_str());
            return false;
        }

        BB_LOG("Library folder ready: %s", libraryPath.string().c_str());

        const int sdlVersion = SDL_GetVersion();
        BB_LOG("SDL %d.%d.%d initialised", SDL_VERSIONNUM_MAJOR(sdlVersion), SDL_VERSIONNUM_MINOR(sdlVersion), SDL_VERSIONNUM_MICRO(sdlVersion));

        BB_LOG("glm %d.%d.%d", GLM_VERSION_MAJOR, GLM_VERSION_MINOR, GLM_VERSION_PATCH);
        BB_LOG("nlohmann_json %d.%d.%d", NLOHMANN_JSON_VERSION_MAJOR, NLOHMANN_JSON_VERSION_MINOR, NLOHMANN_JSON_VERSION_PATCH);

        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
        SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
        SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

        m_window = SDL_CreateWindow(title, width, height, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
        if (m_window == nullptr)
        {
            SDL_Log("Error creating the window: %s", SDL_GetError());
            Shutdown();
            return false;
        }

        m_glContext = SDL_GL_CreateContext(m_window);
        if (m_glContext == nullptr)
        {
            SDL_Log("Error creating the OpenGL context: %s", SDL_GetError());
            Shutdown();
            return false;
        }
        SDL_GL_MakeCurrent(m_window, m_glContext);
        SDL_GL_SetSwapInterval(1);

        if (!gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress))
        {
            BB_ERROR("Error initialising GLAD");
            Shutdown();
            return false;
        }
        BB_LOG("GLAD loaded OpenGL %d.%d functions", GLVersion.major, GLVersion.minor);
        BB_LOG("OpenGL %s", (const char*)glGetString(GL_VERSION));
        BB_LOG("GPU: %s (%s)", (const char*)glGetString(GL_RENDERER), (const char*)glGetString(GL_VENDOR));
        BB_LOG("GLSL %s", (const char*)glGetString(GL_SHADING_LANGUAGE_VERSION));

        int pixelW = 0, pixelH = 0;
        SDL_GetWindowSizeInPixels(m_window, &pixelW, &pixelH);
        glViewport(0, 0, pixelW, pixelH);

        m_timer.Init();

        Texture::InitLibrary();
        ModelImporter::InitLibrary();
        Texture::GenerateLibrary();

        m_scene = std::make_unique<Scene>(); // needs GL loaded: it creates meshes and shaders
        if (m_scene->LoadModel(DEFAULT_MODEL_PATH, true) == nullptr)
            SDL_Log("Could not load the default model '%s'", DEFAULT_MODEL_PATH);

        m_simulation = std::make_unique<Simulation>(*m_scene);

        m_context.window    = m_window;
        m_context.glContext = m_glContext;
        m_context.timer     = &m_timer;
        m_context.render    = &m_renderSettings;
        m_context.scene     = m_scene.get();
        m_context.simulation = m_simulation.get();

        m_running = true;
        return true;
    }

    void Application::Shutdown()
    {
        // GL resources must be released while the context still exists
        const bool wasInitialised = m_scene != nullptr;
        m_simulation.reset();
        m_scene.reset();
        m_context = EngineContext{};
        m_running = false;

        if (wasInitialised)
        {
            ModelImporter::ShutdownLibrary();
            Texture::ShutdownLibrary();
        }

        if (m_glContext != nullptr)
        {
            SDL_GL_DestroyContext(m_glContext);
            m_glContext = nullptr;
        }
        if (m_window != nullptr)
        {
            SDL_DestroyWindow(m_window);
            m_window = nullptr;
        }
        SDL_Quit();
    }

    int Application::Run(Layer& layer) {
        Log::CaptureSDLLogs();
        if (!Init("BigBoxEngine", 1280, 720))
            return -1;

        if (!layer.Init(m_context))
        {
            BB_ERROR("Error initialising the layer");
            Shutdown();
            return -1;
        }

        while (m_running)
        {
            SDL_Event event;
            while (PollEvent(event))
                layer.ProcessEvent(event);

            if (!IsMinimized())
            {
                layer.Update();
                if (layer.WantsToQuit())
                    Quit();
                BeginFrame();
                layer.Render();
                Present();
            }
            else
            {
                SDL_Delay(10);
            }
            EndFrame();
        }

        layer.Shutdown();
        Shutdown();
        return 0;
    }



    bool Application::PollEvent(SDL_Event& event)
    {
        if (!SDL_PollEvent(&event))
            return false;

        switch (event.type)
        {
        case SDL_EVENT_QUIT:
            m_running = false;
            break;
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            if (event.window.windowID == SDL_GetWindowID(m_window))
                m_running = false;
            break;
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
            glViewport(0, 0, event.window.data1, event.window.data2);
            break;
        default:
            break;
        }
        return true;
    }

    bool Application::IsMinimized() const
    {
        return (SDL_GetWindowFlags(m_window) & SDL_WINDOW_MINIMIZED) != 0;
    }

    void Application::BeginFrame()
    {
        const float b = m_renderSettings.brightness;
        glClearColor(m_renderSettings.clearColor[0] * b,
                     m_renderSettings.clearColor[1] * b,
                     m_renderSettings.clearColor[2] * b, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    }

    void Application::Present()
    {
        SDL_GL_SwapWindow(m_window);
    }

    void Application::EndFrame()
    {
        m_timer.EndFrame();
        if (m_simulation != nullptr)
            m_simulation->Update(m_timer.GetDeltaTime());
    }

} // namespace BigBox
