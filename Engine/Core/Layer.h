#pragma once
#include <SDL3/SDL.h>
#include "Core/EngineContext.h"

namespace BigBox {
    class Layer
    {
    public:
        virtual ~Layer() = default;
        virtual bool Init(const EngineContext& context) = 0;
        virtual void ProcessEvent(const SDL_Event& event) = 0;
        virtual void Update() = 0;
        virtual void Render() = 0;
        virtual void Shutdown() = 0;
        virtual bool WantsToQuit() const { return false; }
    };
}