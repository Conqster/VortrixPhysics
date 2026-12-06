// Vortrix Physics Engine
// SPDX-FileCopyrightText: 2026 Jagunmolu (Conqster)
// SPDX-License-Identifier: MIT

#pragma once

#include "Vortrix/Core/BitUtils.h"

namespace vx {

	enum class ConstraintFlags : uint8
	{
		None = 0,
		Active = Bit8(0),    
		SolveVelocity = Bit8(1),    
		SolvePosition = Bit8(2)
	};


	inline ConstraintFlags operator|(ConstraintFlags lhs, ConstraintFlags rhs)
	{
		using T = std::underlying_type_t<ConstraintFlags>;
		return static_cast<ConstraintFlags>(static_cast<T>(lhs) | static_cast<T>(rhs));
	}

	inline ConstraintFlags& operator|=(ConstraintFlags& lhs, ConstraintFlags rhs)
	{
		lhs = lhs | rhs;
		return lhs;
	}

	inline ConstraintFlags operator&(ConstraintFlags lhs, ConstraintFlags rhs)
	{
		using T = std::underlying_type_t<ConstraintFlags>;
		return static_cast<ConstraintFlags>(static_cast<T>(lhs) & static_cast<T>(rhs));
	}

	inline ConstraintFlags& operator&=(ConstraintFlags& lhs, ConstraintFlags rhs)
	{
		lhs = lhs & rhs;
		return lhs;
	}

	inline ConstraintFlags operator~(ConstraintFlags value)
	{
		using T = std::underlying_type_t<ConstraintFlags>;
		return static_cast<ConstraintFlags>(~static_cast<T>(value));
	}

	inline bool Contains(ConstraintFlags value, ConstraintFlags flags)
	{
		using T = std::underlying_type_t<ConstraintFlags>;
		return (static_cast<T>(value) & static_cast<uint8>(flags)) != 0;
	}

} // namespace vx