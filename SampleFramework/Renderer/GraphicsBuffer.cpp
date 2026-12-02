// Part of Vortrix Physics Engine
// SPDX-FileCopyrightText: 2025 Jagunmolu (Conqster)
// SPDX-License-Identifier: MIT

#include "GraphicsBuffer.h"

#include "Vortrix/Core/Core.h"
#include "Vortrix/Core/Logger.h"
#include "Vortrix/Core/Assertion.h"

#include "Vortrix/Core/StackString.h"

#include "SampleFramework/VxGLPlatform.h"


///for my own sanity 
using namespace vx;

constexpr GLenum InferGLUsage(BufferMemory memory, BufferFrequency freq)
{
	switch (memory)
	{
	case BufferMemory::DeviceLocal: return GL_STATIC_DRAW;

	case BufferMemory::HostVisible:
		return (freq == BufferFrequency::Stream) ? GL_STREAM_DRAW : GL_DYNAMIC_DRAW;

	case BufferMemory::HostCached:
		return (freq == BufferFrequency::Stream) ? GL_STREAM_READ : GL_DYNAMIC_READ;

	case BufferMemory::HostPersistent:
		return GL_DYNAMIC_READ;
	}
	return GL_DYNAMIC_READ;
}



void GraphicsBuffer::CreateBuffers(uint32_t* ids, int count)
{
	glCreateBuffers(count, ids);
}

void GraphicsBuffer::Generate(BufferUsage _type, size_t _size, const void* data, BufferMemory mem, BufferFrequency usage_freq)
{
	if (_type == BufferUsage::Vertex || _type == BufferUsage::Index)
	{
		VX_LOG_WARN("vertex and index buffer requires stride and count, buffer not created");
		return;
	}

	type = _type;
	size = _size;
	glCreateBuffers(1, &iD);
	glNamedBufferData(iD, size, data, InferGLUsage(mem, usage_freq));
}

void GraphicsBuffer::Generate(BufferUsage _type, GLsizei data_stride, vx::uint32 _count, const void* data, BufferMemory mem, BufferFrequency usage_freq)
{
	size = data_stride * _count; //index/vertx
	count = _count;
	type = _type;

	glCreateBuffers(1, &iD);
	glNamedBufferData(iD, size, data, InferGLUsage(mem, usage_freq));
}

void GraphicsBuffer::BindVertexLayout(const VertexAttribute* attrib, size_t _count, const vx::uint32 VAO, vx::uint32 stride)
{
	VX_ASSERT_WARN_VOID(type == BufferUsage::Vertex, "Only vertex buffer support Layout binding");

	//also helps to link VAO to VBO
	glBindVertexArray(VAO);
	glBindBuffer(GL_ARRAY_BUFFER, iD);

	//quick hack 
	auto Type_GL = [](VertexAttribute::Type type)
		{
			switch (type)
			{
			case VertexAttribute::Type::Float: return GL_FLOAT;
			case VertexAttribute::Type::Int32: return GL_INT;
			case VertexAttribute::Type::UInt8: return GL_UNSIGNED_BYTE;
			case VertexAttribute::Type::UInt32: return GL_UNSIGNED_INT;
			}

			return GL_FLOAT;
		};



	for (size_t i = 0; i < _count; ++i)
	{
		const auto& a = attrib[i];
		glEnableVertexAttribArray(a.index);
		glVertexAttribPointer(a.index, a.size,
			Type_GL(a.type), a.normalised, stride,
			(const void*)(uintptr_t)a.offset);
	}
}

//use templated fot instancaiom
void GraphicsBuffer::Bind(vx::uint32 slot_point) const
{
	if (type == BufferUsage::Uniform)
		GLCall(glBindBufferRange(GL_UNIFORM_BUFFER, slot_point, iD, 0, (GLsizeiptr)size));
	else if (type == BufferUsage::Storage)
		glBindBufferBase(GL_SHADER_STORAGE_BUFFER, slot_point, iD);

	else if (type == BufferUsage::Vertex)
		glBindBuffer(GL_ARRAY_BUFFER, iD);
	else if (type == BufferUsage::Index)
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, iD);
}

void GraphicsBuffer::SegmentBind(size_t _size, vx::uint32 slot_point, uint32_t offset) const
{

	if (type != BufferUsage::Uniform)
	{
		VX_LOG_WARN("Only uniform buffer support Segment binding");
		return;
	}
	GLCall(glBindBufferRange(GL_UNIFORM_BUFFER, slot_point, iD, offset, static_cast<GLsizeiptr>(_size)));
}

void GraphicsBuffer::ValidateSize(size_t bytes_needed, const void* data)
{
	if (size < bytes_needed)
	{
		//size = bytes_needed * 2;
		size = bytes_needed; //<- might has allocation behaviour 
		GLCall(glNamedBufferData(iD, size, data, GL_DYNAMIC_DRAW));
	}
}



void GraphicsBuffer::ValidateSize(size_t bytes_needed, const void* data, BufferMemory mem, BufferFrequency usage_freq)
{
	if (size < bytes_needed)
	{
		//size = bytes_needed * 2;
		size = bytes_needed; //<- might has allocation behaviour 
		GLCall(glNamedBufferData(iD, size, data, InferGLUsage(mem, usage_freq)));
	}
}

void GraphicsBuffer::Upload(const void* data, uint32_t offset)
{
	GLCall(glNamedBufferSubData(iD, offset, size, data));
}

void GraphicsBuffer::SegmentUpload(const void* data, size_t _size, vx::uint32 offset)
{
	VX_ASSERT(offset + _size <= size, "Trying to write out of bound data");
	GLCall(glNamedBufferSubData(iD, offset, _size, data));
}

void GraphicsBuffer::Orpan()
{
	glNamedBufferData(iD, size, nullptr, GL_DYNAMIC_DRAW);
}

void GraphicsBuffer::Destroy()
{
	GLCall(glDeleteBuffers(1, &iD)); iD = 0;
}

size_t GraphicsBuffer::AlignOffset(size_t offset) const
{
	static GLint ubo_alignment = 0;
	glGetIntegerv(GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT, &ubo_alignment);
	static GLint ssbo_alignment = 0;
	glGetIntegerv(GL_SHADER_STORAGE_BUFFER_OFFSET_ALIGNMENT, &ssbo_alignment);

	size_t alignment = 16;
	if (type == BufferUsage::Uniform)
		alignment = ubo_alignment;
	else if (type == BufferUsage::Storage)
		alignment = ssbo_alignment;

	//round up bitwise math
	return (offset + alignment - 1) & ~(alignment - 1);
}

void GraphicsBuffer::AssignGPULabel(const char* name)
{
	if (iD)
	{
		vx::StackString<32> _name;
		_name << name;
		switch (type)
		{
		case BufferUsage::Vertex:
			_name << " VBO";
			break;
		case BufferUsage::Index:
			_name << " EBO";
			break;
		case BufferUsage::Uniform:
			_name << " UBO";
			break;
		case BufferUsage::Storage:
			_name << " SSBO";
			break;
		}

		glObjectLabel(GL_BUFFER, iD, /*_name.Length()*/-1, _name.Data());
	}
}

