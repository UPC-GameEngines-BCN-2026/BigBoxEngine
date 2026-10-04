#pragma once

#include <SDL3/SDL.h>

class FrameTimer;
struct RenderSettings;

// Pointers to engine-wide systems that editor windows may need.
// The Editor does NOT own them: they live in main() and outlive the Editor.
struct EngineContext
{
    SDL_Window*     window    = nullptr;
    SDL_GLContext   glContext = nullptr;
    FrameTimer*     timer     = nullptr;
    RenderSettings* render    = nullptr;
};
