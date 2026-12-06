// Vortrix Physics Engine
// SPDX-FileCopyrightText: 2026 Jagunmolu (Conqster)
// SPDX-License-Identifier: MIT

#pragma once
#include "Vortrix/Maths/Vec3.h"
#include "Vortrix/Core/BitUtils.h"
#include "Vortrix/Core/Core.h"

namespace vx {


	enum class DynamicsDofs : uint8
	{
		//None = 0,
		TranslateX = Bit8(0),
		TranslateY = Bit8(1),
		TranslateZ = Bit8(2),

		RotationX = Bit8(3),
		RotationY = Bit8(4),
		RotationZ = Bit8(5),

		All = TranslateX |TranslateY | TranslateZ |
				RotationX |RotationY |RotationZ,

		None = !All,
	};




	VX_INLINE bool Contains(DynamicsDofs dof, DynamicsDofs flag)
	{
		return (uint8(dof) & uint8(flag)) != 0;
	}

	VX_INLINE Vec3 AllowedLinearDofsMask(const DynamicsDofs& dof)
	{
		float x = float(Contains(dof, DynamicsDofs::TranslateX));
		float y = float(Contains(dof, DynamicsDofs::TranslateY));
		float z = float(Contains(dof, DynamicsDofs::TranslateZ));
		return Vec3(x, y, z);
	}

	VX_INLINE Vec3 AllowedAngularDofsMask(const DynamicsDofs& dof)
	{
		float x = float(Contains(dof, DynamicsDofs::RotationX));
		float y = float(Contains(dof, DynamicsDofs::RotationY));
		float z = float(Contains(dof, DynamicsDofs::RotationZ));
		return Vec3(x, y, z);
	}
}