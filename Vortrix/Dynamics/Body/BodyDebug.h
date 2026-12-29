// Vortrix Physics Engine
// SPDX-FileCopyrightText: 2025 Jagunmolu (Conqster)
// SPDX-License-Identifier: MIT

#pragma once

#include "BodySimStats.h"
#include "Vortrix/Core/StackString.h"
#include "BodyID.h"
namespace vx{
	/// the goal is to remove debug info, 
	/// whihch is a cold data compared to the Body class
	/// at having string in body which will hurt cache locality 
	VX_SUPPRESS_WARNINGS_PUSH
	struct alignas(8) BodyDebug
	{
		//std::string name;
		BodySimStats simulationStats;							//12 bytes	[16 bytes]
		bool bodyInBroadphase = false; //<-- used for saving & loading 
		StackString<40> name;
	};
	VX_SUPPRESS_WARNING_POP

	static_assert(sizeof(BodyDebug) == 64);
}
