// Vortrix Physics Engine
// SPDX-FileCopyrightText: 2025 Jagunmolu (Conqster)
// SPDX-License-Identifier: MIT

#pragma once

#include "Vortrix/Core/Core.h"
// this here for now 
#include <immintrin.h>

#define VX_VEC_ALIGNMENT sizeof(float) * 4

/// forward declare
namespace vx
{
	enum class Axis : uint8;

	struct Float3;
	struct Float4;
	
	class Vec2;
	class Vec3;
	
	class Vec4;
	
	class Quat;

	class Mat44;
}