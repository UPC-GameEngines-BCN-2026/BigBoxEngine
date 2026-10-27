#include "Core/FrameTimer.h"

#include <algorithm>

#include <SDL3/SDL.h>

namespace BigBox
{
    void FrameTimer::Init()
    {
        m_frequency  = SDL_GetPerformanceFrequency();
        m_frameStart = SDL_GetPerformanceCounter();

        m_fpsLog.reserve(LOG_SIZE);
        m_msLog.reserve(LOG_SIZE);

        SDL_Log("Frame timer initialised (performance frequency: %llu Hz)",
                static_cast<unsigned long long>(m_frequency));
    }

    void FrameTimer::EndFrame()
    {
        if (m_maxFps > 0)
        {
            const Uint64 targetTicks = m_frequency / static_cast<Uint64>(m_maxFps);
            const Uint64 elapsed     = SDL_GetPerformanceCounter() - m_frameStart;

            if (elapsed < targetTicks)
            {
                const Uint64 remainingNs = (targetTicks - elapsed) * SDL_NS_PER_SECOND / m_frequency;
                SDL_DelayPrecise(remainingNs);
            }
        }

        const Uint64 now = SDL_GetPerformanceCounter();
        m_deltaTime  = static_cast<float>(static_cast<double>(now - m_frameStart) /
                                          static_cast<double>(m_frequency));
        m_frameStart = now;
        ++m_frameCount;

        PushSample(m_fpsLog, GetFps());
        PushSample(m_msLog,  m_deltaTime * 1000.0f);
    }

    void FrameTimer::PushSample(std::vector<float>& log, float value)
    {
        if (log.size() < LOG_SIZE)
        {
            log.push_back(value);
        }
        else
        {
            std::rotate(log.begin(), log.begin() + 1, log.end());
            log.back() = value;
        }
    }

} // namespace BigBox
