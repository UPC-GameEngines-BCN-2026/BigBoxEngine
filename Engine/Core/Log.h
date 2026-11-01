#pragma once
#include <deque>
#include <string>

namespace BigBox {

	enum class LogLevel { Info, Warning, Error };

	struct LogEntry {
		LogLevel level;
		float time; //seconds since start
		std::string message;
	};

	namespace Log {
		void Add(LogLevel level, const char* fmt, ...);
		const std::deque<LogEntry>& GetEntries();
		void Clear();
		void CaptureSDLLogs();
	}

} // namespace BigBox

#define BB_LOG(...)	BigBox::Log::Add(BigBox::LogLevel::Info,	__VA_ARGS__)
#define BB_WARN(...)	BigBox::Log::Add(BigBox::LogLevel::Warning, __VA_ARGS__)
#define BB_ERROR(...)	BigBox::Log::Add(BigBox::LogLevel::Error,	__VA_ARGS__)