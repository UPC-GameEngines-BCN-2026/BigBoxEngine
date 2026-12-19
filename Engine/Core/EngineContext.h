#pragma once

#include <SDL3/SDL.h>

namespace BigBox
{

    class FrameTimer;
    class Scene;
    class Simulation;
    struct RenderSettings;

    // Pointers to engine-wide systems that editor windows may need.
    // The Editor does NOT own them: they live in the Application
    struct EngineContext
    {
        SDL_Window*     window    = nullptr;
        SDL_GLContext   glContext = nullptr;
        FrameTimer*     timer     = nullptr;
        RenderSettings* render    = nullptr;
        Scene*          scene     = nullptr;
        Simulation*     simulation = nullptr;
    };

} // namespace BigBox
