// Part of Vortrix Physics Engine
// SPDX-FileCopyrightText: 2025 Jagunmolu (Conqster)
// SPDX-License-Identifier: MIT

#pragma once

typedef int GLint;
typedef int GLsizei;
typedef unsigned int GLenum;


namespace internal {
	static constexpr GLenum kDynDraw = 0x88E8;

	/// GL_FLOAT = 0x1406
	static constexpr GLenum kGLFloat = 0x1406;

	///GL_DEPTH_BUFFER_BIT 0x00000100
	static constexpr GLenum kGLDepthBuffetBit = 0x00000100;
}//namespace internal