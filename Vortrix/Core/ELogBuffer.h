// Vortrix Physics Engine
// SPDX-FileCopyrightText: 2025 Jagunmolu (Conqster)
// SPDX-License-Identifier: MIT

#pragma once


#include "Core.h"
#include "BitUtils.h"

namespace vx
{
	//write to either / both the 
	//console buffer sink 
	//a file output 
	enum class LogBuffer : uint8
	{
		None	= 0,
		Console = Bit8(0),
		File	= Bit8(1)
	};


	inline LogBuffer operator|(LogBuffer lhs, LogBuffer rhs)
	{
		using underlying_t = std::underlying_type_t<LogBuffer>;
		return static_cast<LogBuffer>(static_cast<underlying_t>(lhs) | static_cast<underlying_t>(rhs));
	}

	inline LogBuffer operator|=(LogBuffer& lhs, LogBuffer rhs)
	{
		lhs = lhs | rhs;
		return lhs;
	}

	inline LogBuffer operator&(LogBuffer lhs, LogBuffer rhs)
	{
		using underlying_t = std::underlying_type_t<LogBuffer>;
		return static_cast<LogBuffer>(static_cast<underlying_t>(lhs) & static_cast<underlying_t>(rhs));
	}

	inline bool Contains(const LogBuffer& bits, const LogBuffer& bit)
	{
		using underlying_t = std::underlying_type_t<LogBuffer>;
		return static_cast<underlying_t>(bits & bit) != 0;
	}
} // VPHX namespace