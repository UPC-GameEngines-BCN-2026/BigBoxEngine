#include "Core/Log.h"

#include <cstdarg>
#include <cstdio>
#include <SDL3/SDL.h>

namespace BigBox::Log {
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
		
		SDL_Log("%s", buffer); //still logs outisde engine for debugging purposes

	}

	const std::deque<LogEntry>& GetEntries() {
		return s_entries;
	}
	void Clear() {
		s_entries.clear();
	}
}
