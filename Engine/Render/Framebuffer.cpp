#include "Render/Framebuffer.h"

#include <glad/glad.h>
#include <SDL3/SDL.h>

namespace BigBox
{

	Framebuffer::~Framebuffer()
	{
		Destroy();
	}

	void Framebuffer::Create(int width, int height)
	{
		glGenFramebuffers(1, &m_framebuffer);
		glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);

		glGenTextures(1, &m_colorTexture);
		glBindTexture(GL_TEXTURE_2D, m_colorTexture);

		glTexImage2D(
			GL_TEXTURE_2D,
			0,
			GL_RGBA8,
			width,
			height,
			0,
			GL_RGBA,
			GL_UNSIGNED_BYTE,
			nullptr
		);

		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		glFramebufferTexture2D(
			GL_FRAMEBUFFER,
			GL_COLOR_ATTACHMENT0,
			GL_TEXTURE_2D,
			m_colorTexture,
			0
		);

		//Depth + buffer
		glGenRenderbuffers(1, &m_depthBuffer);
		glBindRenderbuffer(GL_RENDERBUFFER, m_depthBuffer);

		glRenderbufferStorage(
			GL_RENDERBUFFER,
			GL_DEPTH24_STENCIL8,
			width,
			height
		);

		glFramebufferRenderbuffer(
			GL_FRAMEBUFFER,
			GL_DEPTH_STENCIL_ATTACHMENT,
			GL_RENDERBUFFER,
			m_depthBuffer
		);

		if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
		{
			SDL_Log("Screen frambuffer is not complete");
		}

		glBindFramebuffer(GL_FRAMEBUFFER, 0);

		m_width = width;
		m_height = height;
	}

	void Framebuffer::Destroy()
	{
		if (m_depthBuffer != 0)
		{
			glDeleteRenderbuffers(1, &m_depthBuffer);
			m_depthBuffer = 0;
		}

		if (m_colorTexture != 0)
		{
			glDeleteTextures(1, &m_colorTexture);
			m_colorTexture = 0;
		}

		if (m_framebuffer != 0)
		{
			glDeleteFramebuffers(1, &m_framebuffer);
			m_framebuffer = 0;
		}

		m_width = 0;
		m_height = 0;
	}

	void Framebuffer::Resize(int width, int height)
	{
		if (width <= 0 || height <= 0) return;

		if (width == m_width && height == m_height) return;

		Destroy();
		Create(width, height);
	}

	void Framebuffer::Bind() const
	{
		glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);
	}

	void Framebuffer::Unbind() const
	{
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
	}

} // namespace BigBox
