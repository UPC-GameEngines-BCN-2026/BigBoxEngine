#pragma once

#include <cstddef>
#include <vector>

#include <SDL3/SDL_stdinc.h>

namespace BigBox
{
    
    class FrameTimer
    {
    public:
        static constexpr size_t LOG_SIZE = 100;

        void Init();

        void EndFrame();

        void  SetMaxFps(int maxFps)  { m_maxFps = maxFps < 0 ? 0 : maxFps; }
        int   GetMaxFps() const      { return m_maxFps; }
        float GetDeltaTime() const   { return m_deltaTime; }
        float GetFps() const         { return m_deltaTime > 0.0f ? 1.0f / m_deltaTime : 0.0f; }
        Uint64 GetFrameCount() const { return m_frameCount; }

        const std::vector<float>& GetFpsLog() const { return m_fpsLog; }
        const std::vector<float>& GetMsLog()  const { return m_msLog; }

    private:
        static void PushSample(std::vector<float>& log, float value);

        Uint64 m_frequency  = 1;
        Uint64 m_frameStart = 0;
        int    m_maxFps     = 0;
        float  m_deltaTime  = 0.0f;
        Uint64 m_frameCount = 0;

        std::vector<float> m_fpsLog;
        std::vector<float> m_msLog;
    };

} // namespace BigBox
