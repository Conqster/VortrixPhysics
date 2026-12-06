// Vortrix Physics Engine
// SPDX-FileCopyrightText: 2025 Jagunmolu (Conqster)
// SPDX-License-Identifier: MIT

#include "CombineFrictionRestitution.h"
#include "Vortrix/Dynamics/Body/Body.h"


namespace vx {


	float CombinedCoefficient::GetFriction(CombineMode Mode, const Body& body0, const Body& body1)
	{
		const float f0 = body0.FrictionCoeff();
		const float f1 = body1.FrictionCoeff();

		VX_ASSERT(!IsNaN(f0) || !IsNaN(f1), "either bodies friction co-effiecent is nan");

		switch (Mode)
		{
		case vx::CombineMode::Multiply: return f0 * f1;
		case vx::CombineMode::SquareRoot: return Sqrt(f0 * f1);
		case vx::CombineMode::Average: return (f0 + f1) * 0.5f;
		case vx::CombineMode::Minimum: return Min(f0, f1);
		case vx::CombineMode::Maximum: return Max(f0, f1);

		default:
			VX_LOG_WARN("Custom Friction Combine coeffient not supported yet; defaulting to Average");
			return (f0 + f1) * 0.5f;
		}
	}

	float CombinedCoefficient::GetRestitution(CombineMode Mode, const Body& body0, const Body& body1)
	{
		const float r0 = body0.RestitutionCoeff();
		const float r1 = body1.RestitutionCoeff();

		VX_ASSERT(!IsNaN(r0) && !IsNaN(r1), "either bodies friction co-effiecent is nan");

		switch (Mode)
		{
		case vx::CombineMode::Multiply: return r0 * r1;
		case vx::CombineMode::SquareRoot: return Sqrt(r0 * r1);
		case vx::CombineMode::Average: return (r0 + r1) * 0.5f;
		case vx::CombineMode::Minimum: return Min(r0, r1);
		case vx::CombineMode::Maximum: return Max(r0, r1);

		default:
			VX_LOG_WARN("Custom Restitution Combine coeffient not supported yet; defaulting to Average");
			return (r0 + r1) * 0.5f;
		}
	}
}