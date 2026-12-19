#pragma once

#include <memory>

#include <SDL3/SDL.h>

#include "Core/EngineContext.h"
#include "Core/FrameTimer.h"
#include "Core/RenderSettings.h"

namespace BigBox
{

    class Scene;
    class Simulation;

    // Owns the window, the OpenGL context and the engine-wide systems.
    class Application
    {
    public:
        static constexpr const char* GLSL_VERSION = "#version 460";
        static constexpr const char* DEFAULT_MODEL_PATH = "Assets/Resources/Street/Street environment_V01.FBX";

        Application();
        ~Application();

        Application(const Application&) = delete;
        Application& operator=(const Application&) = delete;

        bool Init(const char* title, int width, int height);
        void Shutdown();

        // Same as SDL_PollEvent, but also handles the window events (quit, close, resize)
        bool PollEvent(SDL_Event& event);

        bool IsRunning() const { return m_running; }
        void Quit() { m_running = false; }
        bool IsMinimized() const;

        void BeginFrame(); // clears the backbuffer
        void Present();    // swaps the backbuffer
        void EndFrame();   // frame timing (fps limit, delta time)

        const EngineContext& GetContext() const { return m_context; }

    private:
        SDL_Window*   m_window    = nullptr;
        SDL_GLContext m_glContext = nullptr;

        FrameTimer             m_timer;
        RenderSettings         m_renderSettings;
        std::unique_ptr<Scene> m_scene;
        std::unique_ptr<Simulation> m_simulation;

        EngineContext m_context;
        bool m_running = false;
    };

} // namespace BigBox
