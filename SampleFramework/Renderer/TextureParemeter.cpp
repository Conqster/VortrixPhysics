// Part of Vortrix Physics Engine
// SPDX-FileCopyrightText: 2026 Jagunmolu (Conqster)
// SPDX-License-Identifier: MIT

//#include "SampleFramework/Renderer/TextureParameter.h"
//#include "SampleFramework/VxGLPlatform.h"

//GLint GLConvert::WrapMode(TextureWrap wrap)
//{
//	switch (wrap)
//	{
//	case TextureWrap::Repeat: return GL_REPEAT;
//	case TextureWrap::ClampToEdge: return GL_CLAMP_TO_EDGE;
//	case TextureWrap::ClampToBorder: return GL_CLAMP_TO_BORDER;
//	case TextureWrap::MirroredRepeat: return GL_MIRRORED_REPEAT;
//	}
//
//	VX_LOG_WARN("Unsupported wrap, defaulting to GL_REPEAT");
//	return GL_REPEAT;
//}


//namespace GLConvert {
//
//
//
//	GLint FilterMode(TextureFilter filter)
//	{
//		switch (filter)
//		{
//		case TextureFilter::Nearest: return GL_NEAREST;
//		case TextureFilter::Linear: return GL_LINEAR;
//		}
//
//		VX_LOG_WARN("Unsupported filter, defaulting to GL_LINEAR");
//		return GL_LINEAR;
//	}
//
//
//	GLint Format(TextureFormat fmt)
//	{
//		switch (fmt)
//		{
//		case TextureFormat::R8:	return GL_R8;
//		case TextureFormat::R16: return GL_R16;
//		case TextureFormat::R16F: return GL_R16F;
//		case TextureFormat::R32F: return GL_R32F;
//
//		case TextureFormat::RG8:	return GL_RG8;
//		case TextureFormat::RG16: return GL_RG16;
//		case TextureFormat::RG16F: return GL_RG16F;
//
//		case TextureFormat::RGB8: return GL_RGB8;
//		case TextureFormat::SRGBA8: return GL_SRGB8_ALPHA8;
//		case TextureFormat::RGB16: return GL_RGB16;
//
//		case TextureFormat::RGBA8: return GL_RGBA8;
//		case TextureFormat::RGBA16: return GL_RGBA16;
//		case TextureFormat::RGBA16F: return GL_RGBA16F;
//		case TextureFormat::RGBA32F: return GL_RGBA32F;
//
//		case TextureFormat::Depth: return GL_DEPTH_COMPONENT;
//		case TextureFormat::Depth24: return GL_DEPTH_COMPONENT24;
//		case TextureFormat::Depth32F: return GL_DEPTH_COMPONENT32F;
//		case TextureFormat::Depth24Stencil8: return GL_DEPTH24_STENCIL8;
//		}
//
//
//		VX_LOG_WARN("Unsupported format, defaulting to GL_RGBA");
//		return GL_RGBA;
//	}
//
//	GLint PxFormat(PixelFormat fmt)
//	{
//		switch (fmt)
//		{
//		case PixelFormat::Red: return GL_RED;
//		case PixelFormat::RG: return GL_RG;
//		case PixelFormat::RGB: return GL_RGB;
//		case PixelFormat::RGBA: return GL_RGBA;
//		case PixelFormat::Depth: return GL_DEPTH_COMPONENT;
//		case PixelFormat::DepthStencil: return GL_DEPTH_STENCIL;
//		}
//
//		VX_LOG_WARN("Unsupported pixel format, defaulting to GL_RGBA");
//		return GL_RGBA;
//	}
//
//	GLint PxType(PixelType type)
//	{
//		switch (type)
//		{
//		case PixelType::UByte: return GL_UNSIGNED_BYTE;
//		case PixelType::Float: return GL_FLOAT;
//		case PixelType::UShort: return GL_UNSIGNED_SHORT;
//		}
//
//		VX_LOG_WARN("Unsupported pixel type, defaulting to GL_UNSIGNED_BYTE");
//		return GL_UNSIGNED_BYTE;
//	}
//
//
//
//	GLenum FBOTarget(FramebufferTarget target)
//	{
//		switch (target)
//		{
//		case FramebufferTarget::Default: return GL_FRAMEBUFFER;
//		case FramebufferTarget::Draw: return GL_DRAW_FRAMEBUFFER;
//		case FramebufferTarget::Read: return GL_READ_FRAMEBUFFER;
//		}
//
//		VX_LOG_WARN("Unsupported frame buffer target, defaulting to GL_FRAMEBUFFER");
//		return GL_FRAMEBUFFER;
//	}
//
//	GLenum Attachment(EAttachmentBufferType type)
//	{
//		switch (type)
//		{
//		case EAttachmentBufferType::Colour: return GL_COLOR_ATTACHMENT0;
//		case EAttachmentBufferType::Depth: return GL_DEPTH_ATTACHMENT;
//		case EAttachmentBufferType::DepthStencil: return GL_DEPTH_STENCIL_ATTACHMENT;
//		}
//
//		VX_LOG_WARN("Unsupported attachment type, defaulting to GL_COLOR_ATTACHMENT0");
//		return GL_COLOR_ATTACHMENT0;
//	}
//} //namespace GLConvert