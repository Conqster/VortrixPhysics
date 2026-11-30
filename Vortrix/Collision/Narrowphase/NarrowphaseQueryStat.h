// Vortrix Physics Engine
// SPDX-FileCopyrightText: 2025 Jagunmolu (Conqster)
// SPDX-License-Identifier: MIT

#pragma once

#include "Vortrix/Vortrix.h"

namespace vx {
	struct CollisionResolutionStat
	{
		uint32 numPairReceived = 0;
		uint32 numContactPair = 0;

		uint32 maxAttainedContactPair = 0;
	};
}