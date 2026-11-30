// Vortrix Physics Engine
// SPDX-FileCopyrightText: 2025 Jagunmolu (Conqster)
// SPDX-License-Identifier: MIT

#pragma once

#include "Vortrix/Core/Core.h"
//
//
////forward declare
//namespace vx {
//
//
//	struct Float4
//	{
//		Float4() = default;
//		explicit Float4(float v) : x(v), y(v), z(v) {}
//		Float4(const Float4& rhs) = default;
//		Float4& operator=(const Float4& rhs) = default;
//		constexpr Float4(float _x, float _y, float _z, float _w) :
//			x(_x), y(_y), z(_z), w(_w) {}
//	
//		float& operator[](unsigned int i)
//		{
//			_ASSERT(i < 4);
//			return (&x)[i];
//		}
//	
//		const float& operator[](unsigned int i) const
//		{
//			_ASSERT(i < 4);
//			return (&x)[i];
//		}
//	
//		bool operator ==(const Float4& rhs) const
//		{
//			return x == rhs.x &&
//				y == rhs.y &&
//				z == rhs.z &&
//				w == rhs.w;
//		}
//	
//		bool operator !=(const Float4& rhs) const { return !(*this == rhs); }
//	
//		VX_INLINE std::string ToString() const
//		{
//			char buffer[64];
//			constexpr const char* format = "{x: %.2f, y: %.2f, z: %.2f, w: %.2f}";
//			snprintf(buffer, sizeof(buffer), format, x, y, z, w);
//			return std::string(buffer);
//		}
//	
//		VX_INLINE friend std::ostream& operator<<(std::ostream& os, const Float4& v)
//		{
//			os << "Float4(" << v.x << ", " << v.y << ", " << v.z << ", " << v.w << ")";
//			return os;
//		}
//	
//		float x, y, z, w;
//	};
//	
//	static_assert(std::is_trivial_v<Float4>);
//	static_assert(std::is_standard_layout_v<Float4>);
//	static_assert(sizeof(Float4) == 16);
//	static_assert(alignof(Float4) == alignof(float));
//	static_assert(std::is_trivially_copyable_v<Float4>);
//} //vx