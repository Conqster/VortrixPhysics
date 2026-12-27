// Vortrix Physics Engine
// SPDX-FileCopyrightText: 2025 Jagunmolu (Conqster)
// SPDX-License-Identifier: MIT

#include "Vec2.h"
#include "SimdUtil.h"
#include "MathFunctions.h"

#include "Vortrix/Core/Assertion.h"

#ifndef VX_SIMD_SSE
#include <cstring> 
#endif // !VX_SIMD_SSE


namespace vx
{
	VX_INLINE float& Vec2::operator[](uint32_t i)
	{
		VX_ASSERT(i < 2, "Trying to access invalid Vec2 index");
		return (&x)[i];
	}
	VX_INLINE float const& Vec2::operator[](uint32_t i) const
	{
		VX_ASSERT(i < 2, "Trying to access invalid Vec2 index");
		return (&x)[i];
	}

	VX_INLINE void Vec2::ToZero()
	{
		x = 0.0f;
		y = 0.0f;
	}
	VX_INLINE Vec2 Vec2::Abs() const
	{
		return Vec2(vx::Abs(x), vx::Abs(y));
	}

	VX_INLINE Vec2 Vec2::Sign() const
	{
		return Vec2(std::copysign(1.0f, x), std::copysign(1.0f, y));
	}

	VX_INLINE bool Vec2::IsNaN() const
	{
		return (vx::IsNaN(x) || vx::IsNaN(y));
	}

	VX_INLINE bool Vec2::IsZero(float tolerance) const
	{
		return x <= tolerance && y <= tolerance;
	}
	VX_INLINE bool Vec2::IsApprox(const Vec2& rhs, float tolerance_sq) const
	{
		return (rhs - *this).LengthSq() <= tolerance_sq;
	}

	VX_INLINE bool Vec2::IsNormalised(float tolerance) const
	{
		return vx::Abs(LengthSq() - 1.0f) <= tolerance;
	}

	VX_INLINE bool Vec2::operator == (const Vec2& rhs) const
	{
		return x == rhs.x && y == rhs.y;
	}

	VX_INLINE float Vec2::MinComponent() const
	{
#ifdef VX_SIMD_SSE
		__m128 v = Value();
		v = _mm_min_ps(v, _mm_shuffle_ps(v, v, _MM_SHUFFLE(2, 3, 0, 1)));
		return _mm_cvtss_f32(v);

#else
		return vx::Min(x, y);
#endif // VX_SIMD_SSE
	}

	VX_INLINE float Vec2::MaxComponent() const
	{
#ifdef VX_SIMD_SSE
		__m128 v = Value();
		v = _mm_max_ps(v, _mm_shuffle_ps(v, v, _MM_SHUFFLE(2, 3, 0, 1)));
		return _mm_cvtss_f32(v);
#else
		return vx::Max(x, y);
#endif // VX_SIMD_SSE

	}

	VX_INLINE Vec2 Vec2::Min(const Vec2& lhs, const Vec2& rhs)
	{
#ifdef VX_SIMD_SSE
		__m128 v = _mm_min_ps(lhs.Value(), rhs.Value());
		return Vec2(v);
#else
		return Vec2(
			vx::Min(lhs.x, rhs.x),
			vx::Min(lhs.y, rhs.y));
#endif // VX_SIMD_SSE
	}

	VX_INLINE Vec2 Vec2::Max(const Vec2& lhs, const Vec2& rhs)
	{
#ifdef VX_SIMD_SSE
		__m128 v = _mm_max_ps(lhs.Value(), rhs.Value());
		Vec2 out;
		_mm_storel_pi(reinterpret_cast<__m64*>(&out), v);
		return out;
#else
		return Vec2(
			vx::Max(lhs.x, rhs.x),
			vx::Max(lhs.y, rhs.y));
#endif // VX_SIMD_SSE
	}

	VX_INLINE Vec2 Vec2::Clamp(const Vec2& v, const Vec2& min, const Vec2& max)
	{
#ifdef VX_SIMD_SSE
		__m128 r = _mm_max_ps(_mm_min_ps(v.Value(), max.Value()), min.Value());
		Vec2 out;
		_mm_storel_pi(reinterpret_cast<__m64*>(&out), r);
		return out;
#else
		return Max(Min(v, max), min);
#endif // VX_SIMD_SSE
	}

	VX_INLINE float Vec2::Dot(const Vec2& rhs) const
	{
#ifdef VX_SIMD_SSE
		__m128 m = _mm_mul_ps(Value(), rhs.Value());
		return _mm_cvtss_f32(_mm_dp_ps(m, m, 0x31));

#else
		float dot = 0.0f;
		for (int i = 0; i < 2; ++i)
			dot += ((*this)[i] * rhs[i]);
		return dot;
#endif // VX_SIMD_SSE
	}

	VX_INLINE float Vec2::Angle(const Vec2& to) const
	{
		float len_sq = LengthSq() * to.LengthSq();
		VX_ASSERT(len_sq > kEpsilon, "");

		float r = Dot(to) / vx::Sqrt(len_sq);
		r = vx::Clamp(r, -1.0f, 1.0f);
		return ACos(r);
	}


	VX_INLINE float Vec2::SignedAngle(const Vec2& to) const
	{
		//cross 
		//atan2(VxWy - VyWx, VxWx+VyWy)
		float cross = x * to.y - y * to.x;
		float dot = x * to.x + y * to.y;
		return ATan2(cross, dot);
	}

	VX_INLINE float Vec2::LengthSq() const
	{
#ifdef VX_SIMD_SSE
		//dot product op first 2 & store 1 (x) then extract 1 (0:x) 0x31 ->0011 0001
		__m128 v = Value();
		return _mm_cvtss_f32(_mm_dp_ps(v, v, 0x31));
#else
		float len_sq = 0.0f;
		for (int i = 0; i < 2; ++i)
			len_sq += ((*this)[i] * (*this)[i]);
		return len_sq;
#endif // VX_SIMD_SSE
	}

	VX_INLINE float Vec2::Length() const
	{
#ifdef VX_SIMD_SSE
		//dot product op first 2 & store 1 (x) then extract 1 (0:x) 0x31 ->0011 0001
		__m128 v = Value();
		return _mm_cvtss_f32(_mm_sqrt_ss(_mm_dp_ps(v, v, 0x31)));
#else
		float len_sq = 0.0f;
		for (int i = 0; i < 2; ++i)
			len_sq += ((*this)[i] * (*this)[i]);
		return vx::Sqrt(len_sq);
#endif // VX_SIMD_SSE
	}

	VX_INLINE Vec2 Vec2::Normalised() const
	{
		Vec2 r;
		r.Normalise();
		return r;
	}

	VX_INLINE Vec2& Vec2::Normalise()
	{
#ifdef VX_SIMD_SSE
		///// 0x3f -> 0011 1111 : op first 2 & store 4 (first)
		/////         0zyx dddd 
		__m128 v = Value();
		__m128 dot = _mm_dp_ps(v, v, 0x3f);
		__m128 safe_ep = _mm_max_ps(dot, _mm_set_ps1(1e-6f));
		v = _mm_div_ps(v, _mm_sqrt_ps(safe_ep));
		Store(v);
#else
		float length_sq = 0.0f;
		for (int i = 0; i < 2; ++i)
			length_sq += ((*this)[i] * (*this)[i]);
		if (length_sq > 1e-6f)
		{
			const float inv = 1.0f / vx::Sqrt(length_sq);
			for (int i = 0; i < 2; ++i)
				(*this)[i] *= inv;
		}
#endif // VX_SIMD_SSE

		return *this;
	}


	VX_INLINE Vec2 Vec2::Inverted() const
	{
		//I think simd xor_ps is a waste
		return Vec2(-x, -y);
	}

	VX_INLINE Vec2& Vec2::Invert()
	{
		//I think simd xor_ps is a waste
		x = -x;
		y = -y;
		return *this;
	}


	VX_INLINE Vec2 Vec2::Perpendicular() const
	{
		return Vec2(-y, x);
	}

	VX_INLINE Vec2 Vec2::Project(const Vec2& nor) const
	{
#ifdef VX_SIMD_SSE
		/// 0x33 -> 0011 0011 : op first 2 & store 4 (first)
		///         00yx 00dd 
		__m128 v = Value();
		__m128 n = nor.Value();
		__m128 dot = _mm_dp_ps(v, n, 0x33);
		v = _mm_mul_ps(dot, n);
		return Vec2(v);
#else
		return Dot(nor) * nor;
#endif // VX_SIMD_SSE
	}

	VX_INLINE Vec2 Vec2::Reject(const Vec2& rhs) const
	{
#ifdef VX_SIMD_SSE
		__m128 v = Value();
		__m128 n = rhs.Value();
		__m128 dot = _mm_dp_ps(v, n, 0x33);
		v = _mm_sub_ps(v, _mm_mul_ps(n, dot));
		return Vec2(v);
#else
		return (*this - rhs * Dot(rhs));
#endif // VX_SIMD_SSE
	}

	VX_INLINE Vec2 Vec2::Reflect(const Vec2& nor) const
	{
		/// R = V - 2 * V.Dot(N) * N
#ifdef VX_SIMD_SSE
		__m128 v = Value();
		__m128 n = nor.Value();
		//all lane
		__m128 d = _mm_dp_ps(v, n, 0x33);
		__m128 _2_d = _mm_mul_ps(_mm_set1_ps(2.0f), d);
		__m128 r = _mm_sub_ps(v, _mm_mul_ps(_2_d, n));
		return Vec2(r);
#else
		return *this - (2 * Dot(nor)) * nor;
#endif // VX_SIMD_SSE
	}

	VX_INLINE Vec2 Vec2::Lerp(const Vec2& from, const Vec2& to, float t)
	{
#ifdef VX_SIMD_SSE
		__m128 r = simd::Lerp(from.Value(), to.Value(), t);
		return Vec2(r);
#else
		return Vec2(
			vx::Lerp(from.x, to.x, t),
			vx::Lerp(from.y, to.y, t));
#endif // VX_SIMD_SSE
	}


	VX_INLINE Vec2 Vec2::Sqrt() const
	{
		return Vec2(vx::Sqrt(x), vx::Sqrt(y));
	}

	VX_INLINE Vec2& Vec2::SqrtAssign()
	{
		x = vx::Sqrt(x);
		y = vx::Sqrt(y);
		return *this;
	}

	template<Axis Swizzle_X, Axis Swizzle_Y>
	[[nodiscard]] VX_INLINE Vec2 Vec2::Swizzle() const
	{
		VX_ASSERT(Swizzle_X <= Axis::Y &&
			Swizzle_Y <= Axis::Y , "Vec2 swizzle Z&W is invalid");
		return Vec2(
			static_cast<float>((*this)[int(Swizzle_X)]),
			static_cast<float>((*this)[int(Swizzle_Y)]));
	}

	template<int X, int Y>
	VX_INLINE Vec2 Vec2::Swizzle(const vx::Vec2& a, const vx::Vec2& b)
	{
		VX_ASSERT(X >= 0 && X < 4, "");
		VX_ASSERT(Y >= 0 && Y < 4, "");

		float buffer[4] = { a[0], a[1], b[0], b[1] };
		return Vec2(buffer[X], buffer[Y]);
	}


	VX_INLINE Vec2 Vec2::operator+(const Vec2& rhs) const
	{
#ifdef VX_SIMD_SSE
		return Vec2(_mm_add_ps(Value(), rhs.Value()));
#else
		return Vec2(x + rhs.x, y + rhs.y);
#endif // VX_SIMD_SSE
	}

	VX_INLINE Vec2& Vec2::operator+=(const Vec2& rhs)
	{
#ifdef VX_SIMD_SSE
		Store(_mm_add_ps(Value(), rhs.Value()));
#else
		x += rhs.x;
		y += rhs.y;
#endif // VX_SIMD_SSE
		return *this;
	}

	VX_INLINE Vec2 Vec2::operator-(const Vec2& rhs) const
	{
#ifdef VX_SIMD_SSE
		return Vec2(_mm_sub_ps(Value(), rhs.Value()));
#else
		return Vec2(x - rhs.x, y - rhs.y);
#endif // VX_SIMD_SSE
	}

	VX_INLINE Vec2& Vec2::operator-=(const Vec2& rhs)
	{
#ifdef VX_SIMD_SSE
		Store(_mm_sub_ps(Value(), rhs.Value()));
#else
		x -= rhs.x;
		y -= rhs.y;
#endif // VX_SIMD_SSE
		return *this;
	}

	VX_INLINE Vec2 Vec2::operator*(float scalar) const
	{
#ifdef VX_SIMD_SSE
		return Vec2(_mm_mul_ps(Value(), _mm_set1_ps(scalar)));
#else
		return Vec2(x * scalar, y * scalar);
#endif // VX_SIMD_SSE
	}

	VX_INLINE Vec2 operator*(const float lhs, const Vec2& rhs)
	{
		return rhs * lhs;
	}

	VX_INLINE Vec2& Vec2::operator*=(float scalar)
	{
#ifdef VX_SIMD_SSE
		Store(_mm_mul_ps(Value(), _mm_set1_ps(scalar)));
#else
		x *= scalar;
		y *= scalar;
#endif // VX_SIMD_SSE
		return *this;
	}

	VX_INLINE Vec2 Vec2::operator/(float scalar) const
	{
#ifdef VX_SIMD_SSE
		return Vec2(_mm_div_ps(Value(), _mm_set1_ps(scalar)));
#else
		float inv = 1 / scalar;
		return Vec2(x * inv, y * inv);
#endif // VX_SIMD_SSE
	}
	VX_INLINE Vec2 operator/(const float lhs, const Vec2& rhs)
	{
#ifdef VX_SIMD_SSE
		return Vec2(_mm_div_ps(_mm_set1_ps(lhs), rhs.Value()));
#else
		return Vec2(lhs/rhs.x, lhs/rhs.y);
#endif // VX_SIMD_SSE
	}

	VX_INLINE Vec2& Vec2::operator/=(float scalar)
	{
#ifdef VX_SIMD_SSE
		Store(_mm_div_ps(Value(), _mm_set1_ps(scalar)));
#else
		float inv = 1 / scalar;
		x *= inv;
		y *= inv;
#endif // VX_SIMD_SSE
		return *this;
	}

	VX_INLINE Vec2 Vec2::operator-() const
	{
		return Vec2(-x, -y);
	}

	VX_INLINE Vec2 Vec2::operator*(const Vec2& rhs) const
	{
#ifdef VX_SIMD_SSE
		//broad cast or load scalar
		return Vec2(_mm_mul_ps(Value(), rhs.Value()));
#else
		return Vec2(x * rhs.x, y * rhs.y);
#endif // VX_SIMD_SSE
	}


	VX_INLINE Vec2& Vec2::operator*=(const Vec2& rhs)
	{
#ifdef VX_SIMD_SSE
		//broad cast or load scalar
		Store(_mm_mul_ps(Value(), rhs.Value()));
#else
		x *= rhs.x;
		y *= rhs.y;
#endif // VX_SIMD_SSE
		return *this;
	}

	VX_INLINE Vec2 Vec2::operator/(const Vec2& rhs) const
	{
#ifdef VX_SIMD_SSE
		return Vec2(_mm_div_ps(Value(), rhs.Value()));
#else
		return Vec2(x * rhs.x, y * rhs.y);
#endif // VX_SIMD_SSE
	}

	VX_INLINE Vec2& Vec2::operator/=(const Vec2& rhs)
	{
#ifdef VX_SIMD_SSE
		Store(_mm_div_ps(Value(), rhs.Value()));
#else
		x /= rhs.x;
		y /= rhs.y;
#endif // VX_SIMD_SSE
		return *this;
	}

	VX_INLINE void Vec2::Store(VType v)
	{
#ifdef VX_SIMD_SSE
		_mm_storel_pi(reinterpret_cast<__m64*>(this), v);
#else
		std::memcpy(this, &v, sizeof(*this));
#endif // VX_SIMD_SSE
	}

	VX_INLINE Vec2 Vec2::Rotated(float cos_angle, float sin_angle)
	{
		float _x = x * cos_angle - y * sin_angle;
		float _y = x * sin_angle + y * cos_angle;
		return { _x, _y };
	}

	VX_INLINE Vec2 Vec2::Rotated(float angle)
	{
		return Rotated(Cos(angle), Sin(angle));
	}

	VX_INLINE void Vec2::Rotate(float cos_angle, float sin_angle)
	{
		float _x = x * cos_angle - y * sin_angle;
		float _y = x * sin_angle + y * cos_angle;
		x = _x;
		y = _y;
	}

	VX_INLINE void Vec2::Rotate(float angle)
	{
		return Rotate(Cos(angle), Sin(angle));
	}

	VX_INLINE Vec2::VType Vec2::Value() const
	{
#ifdef VX_SIMD_SSE
		return _mm_setr_ps(x, y, 0.0f, 0.0f);
#else
		VType temp;
		std::memcpy(&temp, this, sizeof(VType));
		return temp;
#endif // VX_SIMD_SSE
	}

}