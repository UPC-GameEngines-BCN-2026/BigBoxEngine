#include "Core/Log.h"

#include <cstdarg>
#include <cstdio>
#include <SDL3/SDL.h>

namespace BigBox::Log {

	static SDL_LogOutputFunction s_defaultOutput = nullptr;
	static void* s_defaultUserdata = nullptr;

	static void SDLLogCallback(void*, int category, SDL_LogPriority priority, const char* message) {
		LogLevel level = LogLevel::Info;
		if (priority == SDL_LOG_PRIORITY_WARN)
			level = LogLevel::Warning;
		if (priority >= SDL_LOG_PRIORITY_ERROR)
			level = LogLevel::Error;
		Add(level, "%s", message);
	}

	void CaptureSDLLogs() {
		s_defaultUserdata = SDL_GetDefaultLogOutputFunction();
		SDL_SetLogOutputFunction(SDLLogCallback, nullptr);
	}


	static std::deque<LogEntry> s_entries;
	static const size_t MAX_ENTRIES = 1000; //older entries will be removed when this limit is reached so memory usage doesn't grow indefinitely

	void Add(LogLevel level, const char* fmt, ...) {
		char buffer[1024];
		va_list args;
		va_start(args, fmt);
		vsnprintf(buffer, sizeof(buffer), fmt, args);
		va_end(args);

		s_entries.push_back({ level, SDL_GetTicks() / 1000.0f, buffer });
		if (s_entries.size() > MAX_ENTRIES) {
			s_entries.pop_front();
		}
		
		if (s_defaultOutput)
			s_defaultOutput(s_defaultUserdata, SDL_LOG_CATEGORY_APPLICATION, SDL_LOG_PRIORITY_INFO, buffer);

		//SDL_Log("%s", buffer); //still logs outisde engine for debugging purposes
	}

	const std::deque<LogEntry>& GetEntries() {
		return s_entries;
	}
	void Clear() {
		s_entries.clear();
	}
}
