// Vortrix Physics Engine
// SPDX-FileCopyrightText: 2025 Jagunmolu (Conqster)
// SPDX-License-Identifier: MIT

#pragma once

#include "Core.h"
#include "BitUtils.h"


namespace vx
{
	namespace Profiler
	{
		//TO-DO: fix Profile mode should only be mutually exclusive choice
		enum class ProfileMode : uint8
		{
			None			= 0,
			Deterministic	= Bit8(0),
			VariableRate	= Bit8(1),
			All				= Deterministic | VariableRate 
		};


		inline ProfileMode operator|(ProfileMode lhs, ProfileMode rhs)
		{
			using underlying_t = std::underlying_type_t<ProfileMode>;
			return static_cast<ProfileMode>(static_cast<underlying_t>(lhs) | static_cast<underlying_t>(rhs));
		}


		inline ProfileMode operator&(ProfileMode lhs, ProfileMode rhs)
		{
			using underlying_t = std::underlying_type_t<ProfileMode>;
			return static_cast<ProfileMode>(static_cast<underlying_t>(lhs) & static_cast<underlying_t>(rhs));
		}

		inline bool Contains(const ProfileMode& bits, const ProfileMode& bit)
		{
			using underlying_t = std::underlying_type_t<ProfileMode>;
			return static_cast<underlying_t>(bits & bit) != 0;
		}

		inline bool Any(const ProfileMode& bits)
		{
			using underlying_t = std::underlying_type_t<ProfileMode>;
			return static_cast<underlying_t>(bits) != 0;
		}
	}
}