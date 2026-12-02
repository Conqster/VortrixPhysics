#include "Framebuffer.h"

#include "SampleFramework/VxGLPlatform.h"

template class RenderTarget<TextureRTDesc, RenderbufferRTDesc>;

bool Renderbuffer::CreateRenderTarget(uint32_t w, uint32_t h, TextureFormat internal_format)
{
	mWidth = w;
	mHeight = h;
	mInternalFormat = internal_format;

	glGenRenderbuffers(1, &mID);
	glBindRenderbuffer(GL_RENDERBUFFER, mID);
	glRenderbufferStorage(GL_RENDERBUFFER, GLConvert::Format(internal_format), mWidth, mHeight);

	return true;
}

void Renderbuffer::Resize(uint32_t width, uint32_t height)
{
	mWidth = width;
	mHeight = height;
	glBindRenderbuffer(GL_RENDERBUFFER, mID);
	glRenderbufferStorage(GL_RENDERBUFFER, GLConvert::Format(mInternalFormat), mWidth, mHeight);
}

void Renderbuffer::Destroy()
{
	glDeleteRenderbuffers(1, &mID);
}

void Framebuffer::Create()
{
	glGenFramebuffers(1, &mID);
}

void Framebuffer::AttachColour(IAttachment* p_attachment)
{
	ValidateSize(p_attachment);

	mColourAttachments.push_back(p_attachment);

	uint32_t col_att_idx = static_cast<uint32>(mColourAttachments.size() - 1);

	Bind();

	if (p_attachment->Type() == EAttachmentType::Texture)
	{
		glFramebufferTexture2D(GL_FRAMEBUFFER,
			GL_COLOR_ATTACHMENT0 + col_att_idx,
			GL_TEXTURE_2D,
			p_attachment->ID(), 0);
	}
	else if (p_attachment->Type() == EAttachmentType::Renderbuffer)
	{
		glFramebufferRenderbuffer(GL_FRAMEBUFFER,
			GL_COLOR_ATTACHMENT0 + col_att_idx,
			GL_RENDERBUFFER,
			p_attachment->ID());
	}

	VX_ASSERT_WARN(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE,
		"[FRAMEBUFFER ERROR]: Framebuffer did not complete!!!!");
}

void Framebuffer::AttachDepth(IAttachment* p_attachment)
{
	ValidateSize(p_attachment);


	VX_ASSERT_WARN(mDepthAttachment == nullptr, "[FRAMEBUFFER WARNING]: already has a depth attachment!!!!");

	mDepthAttachment = p_attachment;

	EAttachmentBufferType buffer_type = AttachmentTypeFromFormat(mDepthAttachment->Format());

	Bind();

	if (p_attachment->Type() == EAttachmentType::Texture)
	{
		glFramebufferTexture2D(GL_FRAMEBUFFER,
			GLConvert::Attachment(buffer_type),
			GL_TEXTURE_2D,
			p_attachment->ID(), 0);
	}
	else if (p_attachment->Type() == EAttachmentType::Renderbuffer)
	{
		glFramebufferRenderbuffer(GL_FRAMEBUFFER,
			GLConvert::Attachment(buffer_type),
			GL_RENDERBUFFER,
			p_attachment->ID());
	}


	VX_ASSERT_WARN(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE,
		"[FRAMEBUFFER ERROR]: Framebuffer did not complete!!!!");
}

void Framebuffer::Bind(FramebufferTarget target) const
{
	GLCall(glBindFramebuffer(GLConvert::FBOTarget(target), mID));
}

void Framebuffer::Blit(const FrameBlitInfo& blit_info)
{
	if (!blit_info.readFBO)
		return;

	blit_info.readFBO->Bind(FramebufferTarget::Read);
	(blit_info.writeFBO) ? blit_info.writeFBO->Bind(FramebufferTarget::Draw) : glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);

	glBlitFramebuffer(
		static_cast<int>(blit_info.srcCoord.X()), static_cast<int>(blit_info.srcCoord.Y()),
		static_cast<int>(blit_info.srcSize.X()), static_cast<int>(blit_info.srcSize.Y()),
		static_cast<int>(blit_info.dstCoord.X()), static_cast<int>(blit_info.dstCoord.Y()),
		static_cast<int>(blit_info.dstSize.X()), static_cast<int>(blit_info.dstSize.Y()),
		blit_info.mask, GLConvert::FilterMode(blit_info.filter));

	//unsigned int fbo0 = blit_info.readFBO->ID();
	//unsigned int fbo1 = (blit_info.writeFBO) ? blit_info.writeFBO->ID() : 0;
	//glBlitNamedFramebuffer(fbo0, fbo1,
	//	blit_info.srcCoord.X(), blit_info.srcCoord.Y(),
	//	blit_info.srcSize.X(), blit_info.srcSize.Y(),
	//	blit_info.dstCoord.X(), blit_info.dstCoord.Y(),
	//	blit_info.dstSize.X(), blit_info.dstSize.Y(),
	//	blit_info.mask, GLConvert::FilterMode(blit_info.filter));
}

void Framebuffer::Destroy()
{
	GLCall(glDeleteFramebuffers(1, &mID));
	mColourAttachments.clear();
	mDepthAttachment = nullptr;
	mID = 0;
}

void ShadowMapRenderTarget::Bind(uint32_t x_offset, uint32_t y_offset)
{
	mFramebuffer.Bind();
	uint32_t w = mDepthAttachment.Width();
	uint32_t h = mDepthAttachment.Height();
	GLCall(glViewport(x_offset, y_offset, w, h));
	GLCall(glDrawBuffer(GL_NONE));
	GLCall(glReadBuffer(GL_NONE));
}

void ShadowMapRenderTarget::BindAttachment(uint32_t, uint32_t slot)
{
	//read shadow map
//ignore idx; since only one attachment is availabe
//glActiveTexture(GL_TEXTURE0 + slot);
//glBindTexture(GL_TEXTURE_2D, mDepthAttachment.ID());
	glBindTextureUnit(slot, mDepthAttachment.ID());
	//mTexture.Bind(slot);
}



template<typename ColourDesc, typename DepthDesc>
inline void RenderTarget<ColourDesc, DepthDesc>::Bind(uint32_t x_offset, uint32_t y_offset)
{
	uint32_t w, h = 0;
	if constexpr (AttachmentPolicy<ColourDesc>::kHasAttachment)
	{
		w = mColourAttachment.Width();
		h = mColourAttachment.Height();
	}
	else if constexpr (AttachmentPolicy<DepthDesc>::kHasAttachment)
	{
		w = mDepthAttachment.Width();
		h = mDepthAttachment.Height();
	}
	else
		VX_LOG_WARN("No attachment found; undefined viewport");


	mFramebuffer.Bind();
	GLCall(glViewport(x_offset, y_offset, w, h));

	if (mBindCallback) mBindCallback(this);
}
