// Vortrix Physics Engine
// SPDX-FileCopyrightText: 2026 Jagunmolu (Conqster)
// SPDX-License-Identifier: MIT

#pragma once

#include "ERenderInstanceFlags.h"
#include "ETextAlignment.h"

namespace vx {
	struct RenderSettings
	{
		RenderInstanceFlags sphereInstanceFlags = RenderInstanceFlags::CastShadow | RenderInstanceFlags::ReceiveShadow;// | RenderInstanceFlags::UseTexture;
		RenderInstanceFlags boxInstanceFlags = RenderInstanceFlags::CastShadow | RenderInstanceFlags::ReceiveShadow;
		RenderInstanceFlags planeInstanceFlags = RenderInstanceFlags::ReceiveShadow;
		RenderInstanceFlags capsuleInstanceFlags = RenderInstanceFlags::CastShadow | RenderInstanceFlags::ReceiveShadow;
	
		TextAlignment textAlignment = TextAlignment::Center;
		float textScale = 0.0003f;
		bool useTestDynamicScale = true;

		bool drawWorldAxes = true;
		float worldAxesLength = 35.0f;
	};
}
