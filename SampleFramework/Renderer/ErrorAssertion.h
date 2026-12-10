// Part of Vortrix Physics Engine
// SPDX-FileCopyrightText: 2025 Jagunmolu (Conqster)
// SPDX-License-Identifier: MIT

#pragma once

#define VX_GPU_DEBUG_DEPRECATED 1
//TODO(Conqster): later use a physcis core logger

#if defined(__clang__)
	#define ASSERT(x) if(!(x)) __builtin_trap();
#elif defined(_MSC_VER)
	#define ASSERT(x) if(!(x)) __debugbreak();
#else
	#error Unknown compiler for break trap
#endif // defined(__clang__)

#if VX_GPU_DEBUG_DEPRECATED
#define GLCall(x) \
	do { \
		GLClearError(__FILE__, __LINE__); \
		x; \
		ASSERT(GLLogCall(#x, __FILE__, __LINE__)); \
	} while (0)
#else
#define GLCall(x) x
#endif // VX_GPU_DEBUG_DEPRECATED

void GLClearError(const char* file, int line);
bool GLLogCall(const char* func, const char* file, int line);