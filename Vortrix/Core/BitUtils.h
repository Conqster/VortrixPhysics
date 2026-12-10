// Vortrix Physics Engine
// SPDX-FileCopyrightText: 2026 Jagunmolu (Conqster)
// SPDX-License-Identifier: MIT

#pragma once

#include "Core.h"
#include "Assertion.h"

namespace vx {


	template<typename T>
	inline constexpr T Bit(unsigned x)
	{
		[[maybe_unused]] constexpr uint32 k_bit_size = sizeof(T) * 8;
		VX_ASSERT(x < k_bit_size);
		return T(1) << x;
	}

	inline constexpr uint32 Bit32(unsigned x) { return Bit<uint32>(x); }
	inline constexpr uint16 Bit16(unsigned x) { return Bit<uint16>(x); }
	inline constexpr uint8 Bit8(unsigned x) { return Bit<uint8>(x); }


	template<typename T>
	constexpr T WrapPowerof2(const T& value, const T& end) { return value & end; }

	template<typename T>
	constexpr bool IsPowerof2(T value) { return value > 0 && (value & (value - 1)) == 0; }

	/// rounding about the power of 2 
	/// See https://graphics.stanford.edu/%7Eseander/bithacks.html#RoundUpPowerOf2
	/// https://codeforces.com/blog/entry/138850
	template<typename T>
	constexpr T RoundUpPowerof2(T value)
	{
		value--;
		value |= value >> 1;
		value |= value >> 2;
		value |= value >> 4;
		value |= value >> 8;
		value |= value >> 16;
		return ++value;
	}
	/// rounding about the power of 2 
	/// See https://graphics.stanford.edu/%7Eseander/bithacks.html#RoundUpPowerOf2
	/// https://codeforces.com/blog/entry/138850
	template<typename T>
	constexpr T RoundDownPowerof2(T value)
	{
		value |= value >> 1;
		value |= value >> 2;
		value |= value >> 4;
		value |= value >> 8;
		value |= value >> 16;
		return (value >> 1) + 1;
	}


	inline unsigned int ScanTrailingZeros(uint32 inValue)
	{
		if (inValue == 0) //convention; all 32 bits are zero
			return 32;

#if defined(VX_PLATFORM_WINDOWS)
		unsigned long result;
		_BitScanForward(&result, inValue);
		return static_cast<unsigned int>(result);
#elif defined(VX_PLATFORM_LINUX)
		return static_cast<unsigned int>(__builtin_ctz(inValue));
#else
		#error "Unknown platfomr
#endif //defined(VX_PLATFORM_WINDOWS)


	}
} ///namespace vx