#pragma once

namespace BigBox
{

	class Framebuffer
	{
	public:
		Framebuffer() = default;
		~Framebuffer();

		Framebuffer(const Framebuffer&) = delete;
		Framebuffer& operator=(const Framebuffer&) = delete;

		void Resize(int width, int height);

		void Bind() const;
		void Unbind() const;

		unsigned int GetColorTexture() const { return m_colorTexture; }
		int GetWidth() const { return m_width; }
		int GetHeight() const { return m_height; }

	private:
		void Create(int width, int height);
		void Destroy();

	private:
		unsigned int m_framebuffer = 0;
		unsigned int m_colorTexture = 0;
		unsigned int m_depthBuffer = 0;

		int m_width = 0;
		int m_height = 0;
	};

} // namespace BigBox
