#include "Render/Texture.h"

#include <utility>
#include <vector>

#include <glad/glad.h>
#include <IL/il.h>
#include <SDL3/SDL.h>

#include "Core/FileUtils.h"
#include "Core/Log.h"

namespace BigBox
{

	static const int CHECKERS_SIZE = 64;

	static GLint ToGLFilter(TextureFilter filter)
	{
		switch (filter)
		{
		case TextureFilter::Nearest:              return GL_NEAREST;
		case TextureFilter::Linear:               return GL_LINEAR;
		case TextureFilter::NearestMipmapNearest: return GL_NEAREST_MIPMAP_NEAREST;
		case TextureFilter::LinearMipmapNearest:  return GL_LINEAR_MIPMAP_NEAREST;
		case TextureFilter::NearestMipmapLinear:  return GL_NEAREST_MIPMAP_LINEAR;
		case TextureFilter::LinearMipmapLinear:   return GL_LINEAR_MIPMAP_LINEAR;
		default:                                  return GL_LINEAR;
		}
	}

	static GLint ToGLWrap(TextureWrap mode)
		{
		switch (mode)
		{
		case TextureWrap::Repeat:          return GL_REPEAT;
		case TextureWrap::ClampToEdge:     return GL_CLAMP_TO_EDGE;
		case TextureWrap::MirroredRepeat:  return GL_MIRRORED_REPEAT;
		default:                           return GL_REPEAT;
		}
	}

	static ILenum ToDevILType(const std::string& extension)
	{
		if (extension == "png")                       return IL_PNG;
		if (extension == "dds")                       return IL_DDS;
		if (extension == "jpg" || extension == "jpeg") return IL_JPG;
		if (extension == "tga")                       return IL_TGA;
		if (extension == "bmp")                       return IL_BMP;
		return IL_TYPE_UNKNOWN;
	}

	const char* TextureFilterToName(TextureFilter filter)
	{
		switch (filter)
		{
		case TextureFilter::Nearest:              return "Nearest";
		case TextureFilter::Linear:               return "Linear";
		case TextureFilter::NearestMipmapNearest: return "Nearest Mipmap Nearest";
		case TextureFilter::LinearMipmapNearest:  return "Linear Mipmap Nearest";
		case TextureFilter::NearestMipmapLinear:  return "Nearest Mipmap Linear";
		case TextureFilter::LinearMipmapLinear:   return "Linear Mipmap Linear";
		default:                                  return "Unknown";
		}
	}

	void Texture::InitLibrary()
	{
		ilInit();

		ilEnable(IL_ORIGIN_SET);
		ilOriginFunc(IL_ORIGIN_LOWER_LEFT);

		SDL_Log("DevIL initialised (version %d)", GetLibraryVersion());
	}

	void Texture::ShutdownLibrary()
	{
		ilShutDown();
	}

	int Texture::GetLibraryVersion()
	{
		return ilGetInteger(IL_VERSION_NUM);
	}

	std::shared_ptr<Texture> Texture::LoadFromFile(std::string path,
					const TextureImportSettings& settings)
	{
		size_t size = 0;
		void* data = SDL_LoadFile(path.c_str(), &size);
		if (data == nullptr)
		{
			BB_ERROR("Texture: could not open '%s': %s", path.c_str(), SDL_GetError());
			return nullptr;
		}

		std::shared_ptr<Texture> texture = LoadFromMemory(
			data, size, path, FileUtils::GetExtension(path));

		SDL_free(data);

		if (texture == nullptr)
			return nullptr;

		// Apply import settings
		texture->SetMinFilter(settings.minFilter);
		texture->SetMagFilter(settings.magFilter);
		texture->SetWrapMode(settings.wrapMode);

		return texture;
	}

	std::shared_ptr<Texture> Texture::LoadFromMemory(const void* data, size_t size, const std::string& name, const std::string& extension)
	{
		ILuint image = 0;
		ilGenImages(1, &image);
		ilBindImage(image);

		if (!ilLoadL(ToDevILType(extension), data, static_cast<ILuint>(size)))
		{
			BB_ERROR("Texture: DevIL could not decode '%s' (error 0x%04X)", name.c_str(), ilGetError());
			ilDeleteImages(1, &image);
			return nullptr;
		}

		if (!ilConvertImage(IL_RGBA, IL_UNSIGNED_BYTE))
		{
			BB_ERROR("Texture: could not convert '%s' to RGBA (error 0x%04X)", name.c_str(), ilGetError());
			ilDeleteImages(1, &image);
			return nullptr;
		}

		const int width  = ilGetInteger(IL_IMAGE_WIDTH);
		const int height = ilGetInteger(IL_IMAGE_HEIGHT);

		std::shared_ptr<Texture> texture(new Texture(name, width, height, ilGetData()));
		ilDeleteImages(1, &image);

		BB_LOG("Texture loaded: '%s' (%dx%d)", name.c_str(), width, height);
		return texture;
	}

	std::shared_ptr<Texture> Texture::CreateCheckers()
	{
		std::vector<unsigned char> pixels(CHECKERS_SIZE * CHECKERS_SIZE * 4);
		for (int i = 0; i < CHECKERS_SIZE; ++i)
		{
			for (int j = 0; j < CHECKERS_SIZE; ++j)
			{
				unsigned char c = 0;
				if ((((i & 0x8) == 0) ^ ((j & 0x8) == 0)) == true)
					c = 255;
				else
					c = 0;
				unsigned char* pixel = &pixels[(i * CHECKERS_SIZE + j) * 4];
				pixel[0] = c;
				pixel[1] = c;
				pixel[2] = c;
				pixel[3] = 255;
			}
		}

		std::shared_ptr<Texture> texture(new Texture("Checkers", 64, 64, pixels.data()));
		texture->SetMagFilter(TextureFilter::Nearest);
		return texture;
	}

	Texture::Texture(std::string path, int width, int height, const unsigned char* rgbaPixels)
		: m_width(width), m_height(height), m_path(std::move(path))
	{
		glGenTextures(1, &m_id);
		glBindTexture(GL_TEXTURE_2D, m_id);

		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgbaPixels);

		glGenerateMipmap(GL_TEXTURE_2D);

		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, ToGLFilter(m_minFilter));
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, ToGLFilter(m_magFilter));

		glBindTexture(GL_TEXTURE_2D, 0);
	}

	Texture::~Texture()
	{
		if (m_id != 0)
			glDeleteTextures(1, &m_id);
	}

	void Texture::Bind(unsigned int unit) const
	{
		glActiveTexture(GL_TEXTURE0 + unit);
		glBindTexture(GL_TEXTURE_2D, m_id);
	}

	void Texture::Unbind(unsigned int unit)
	{
		glActiveTexture(GL_TEXTURE0 + unit);
		glBindTexture(GL_TEXTURE_2D, 0);
	}

	void Texture::SetMinFilter(TextureFilter filter)
	{
		m_minFilter = filter;
		glBindTexture(GL_TEXTURE_2D, m_id);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, ToGLFilter(filter));
		glBindTexture(GL_TEXTURE_2D, 0);
	}

	void Texture::SetMagFilter(TextureFilter filter)
	{
		if (filter != TextureFilter::Nearest && filter != TextureFilter::Linear)
			return;

		m_magFilter = filter;
		glBindTexture(GL_TEXTURE_2D, m_id);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, ToGLFilter(filter));
		glBindTexture(GL_TEXTURE_2D, 0);
	}

	void Texture::SetWrapMode(TextureWrap mode)
	{
		m_wrapMode = mode;

		glBindTexture(GL_TEXTURE_2D, m_id);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, ToGLWrap(mode));
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, ToGLWrap(mode));
		glBindTexture(GL_TEXTURE_2D, 0);
	}

}
