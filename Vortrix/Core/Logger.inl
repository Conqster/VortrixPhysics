// Vortrix Physics Engine
// SPDX-FileCopyrightText: 2025 Jagunmolu (Conqster)
// SPDX-License-Identifier: MIT

#include "Logger.h"
#include "StackString.h"

namespace vx
{

	template<typename... Args>
	void Logger::Log(LogLevel lvl, Args&&... args)
	{
		if (lvl < mMinLevel || mTargetBuffer == LogBuffer::None)
			return;

		StackString<512> buff;
		((buff << std::forward<Args>(args)), ...);

		if (!buff.Empty())
			WriteLine(lvl, buff.Data(), buff.Length());
	}


	void Logger::SetFileLogging(const std::string& filename, bool append = false)
	{
		mFilePath = filename + ".log";
		bAppendToFile = append;
		TryOpenFile();
	}

	constexpr const char* Logger::LevelToChar(LogLevel lvl) noexcept
	{
		switch (lvl)
		{
		case LogLevel::Debug:	return "DEBUG";
		case LogLevel::Info:	return "INFO";
		case LogLevel::Warning:return "WARNING";
		case LogLevel::Error:	return "ERROR";
		default:				return "?    ";
		}
	}

	constexpr const char* Logger::LevelAnsiColour(LogLevel lvl) noexcept
	{
		switch (lvl)
		{
		case LogLevel::Debug:	return kAnsiCyanColour;
		case LogLevel::Info:	return kAnsiGreenColour;
		case LogLevel::Warning:return kAnsiYellowColour;
		case LogLevel::Error:	return kAnsiRedColour;
		default:				return kAnsiResetColour;
		}
	}
} // VPHX namespace