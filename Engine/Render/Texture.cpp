#include "Render/Texture.h"

#include <utility>
#include <vector>

#include <glad/glad.h>
#include <IL/il.h>
#include <IL/ilu.h>
#include <SDL3/SDL.h>
#include <fstream>
#include <nlohmann/json.hpp>
#include <filesystem>
#include <algorithm>
#include <cctype>
#include <unordered_map>
#include <functional>
#include <string_view>
#include <unordered_set>

#include "Core/FileUtils.h"
#include "Core/Log.h"

#ifndef BIGBOX_PROJECT_ROOT
#define BIGBOX_PROJECT_ROOT "."
#endif

namespace BigBox
{

	static const int CHECKERS_SIZE = 64;
	static std::unordered_map<std::string, std::weak_ptr<Texture>> s_textureCache;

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
		iluInit();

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

	TextureImportSettings Texture::LoadImportSettings(const std::string& path)
	{
		TextureImportSettings settings;

		std::string metaPath = path + ".meta";
		std::ifstream metaFile(metaPath);

		// Keep default settings if the meta file does not exist
		if (!metaFile.is_open())
			return settings;

		nlohmann::json meta = nlohmann::json::parse(
			metaFile, nullptr, false);

		if (meta.is_discarded() || !meta.is_object())
			return settings;

		if (meta.contains("minFilter") && meta["minFilter"].is_number_integer())
		{
			int value = meta["minFilter"].get<int>();

			if (value >= 0 && value < static_cast<int>(TextureFilter::Count))
				settings.minFilter = static_cast<TextureFilter>(value);
		}

		if (meta.contains("magFilter") && meta["magFilter"].is_number_integer())
		{
			int value = meta["magFilter"].get<int>();

			if (value == 0 || value == 1)
				settings.magFilter = static_cast<TextureFilter>(value);
		}

		if (meta.contains("wrapMode") && meta["wrapMode"].is_number_integer())
		{
			int value = meta["wrapMode"].get<int>();

			if (value >= 0 && value <= 2)
				settings.wrapMode = static_cast<TextureWrap>(value);
		}

		if (meta.contains("flipX") && meta["flipX"].is_boolean())
			settings.flipX = meta["flipX"].get<bool>();

		if (meta.contains("flipY") && meta["flipY"].is_boolean())
			settings.flipY = meta["flipY"].get<bool>();

		if (meta.contains("useLibrary") && meta["useLibrary"].is_boolean())
			settings.useLibrary = meta["useLibrary"].get<bool>();

		// Return the loaded import settings
		return settings;
	}

	bool Texture::ImportToLibrary(
		const std::string& path,
		const TextureImportSettings& settings)
	{
		// Determine the Library destination
		std::filesystem::path sourcePath =
			std::filesystem::absolute(path);

		std::filesystem::path assetsPath =
			std::filesystem::path(BIGBOX_PROJECT_ROOT) / "Assets";

		std::filesystem::path relativePath =
			sourcePath.lexically_relative(assetsPath);

		if (relativePath.empty() || *relativePath.begin() == "..")
			return false;

		std::filesystem::path libraryPath =
			std::filesystem::path(BIGBOX_PROJECT_ROOT)
			/ "Library" / relativePath;

		libraryPath.replace_extension(".png");

		// Check whether the imported texture is up to date
		std::filesystem::path metaPath = path + ".meta";

		std::error_code error;

		if (std::filesystem::exists(libraryPath))
		{
			auto libraryTime =
				std::filesystem::last_write_time(libraryPath, error);

			if (!error)
			{
				auto sourceTime =
					std::filesystem::last_write_time(sourcePath, error);

				if (!error)
				{
					bool upToDate = libraryTime >= sourceTime;

					if (std::filesystem::exists(metaPath))
					{
						auto metaTime =
							std::filesystem::last_write_time(metaPath, error);

						if (!error && metaTime > libraryTime)
							upToDate = false;
					}

					if (upToDate)
						return true;
				}
			}
		}

		//Load the original image
		// Clear previous DevIL errors
		while (ilGetError() != IL_NO_ERROR) {}

		ILuint image = 0;
		ilGenImages(1, &image);

		ILenum devilError = ilGetError();

		if (devilError != IL_NO_ERROR)
		{
			BB_ERROR("DevIL ilGenImages error: %s",
				iluErrorString(devilError));
			return false;
		}

		ilBindImage(image);

		devilError = ilGetError();

		if (devilError != IL_NO_ERROR)
		{
			BB_ERROR("DevIL ilBindImage error: %s",
				iluErrorString(devilError));
			ilDeleteImages(1, &image);
			return false;
		}

		if (!ilLoadImage(path.c_str()))
		{
			size_t fileSize = 0;

			void* fileData = SDL_LoadFile(path.c_str(), &fileSize);

			if (fileData == nullptr)
			{
				BB_ERROR("Could not read texture file: %s", path.c_str());
				ilDeleteImages(1, &image);
				return false;
			}

			std::string extension = sourcePath.extension().string();

			if (!extension.empty() && extension[0] == '.')
				extension.erase(0, 1);

			std::transform(
				extension.begin(),
				extension.end(),
				extension.begin(),
				[](unsigned char c) { return static_cast<char>(std::tolower(c)); });

			ILenum imageType = ToDevILType(extension);

			if (!ilLoadL(imageType, fileData, static_cast<ILuint>(fileSize)))
			{
				ILenum devilError = ilGetError();

				BB_ERROR("DevIL could not decode texture: %s (0x%04X)",
					iluErrorString(devilError), devilError);

				SDL_free(fileData);
				ilDeleteImages(1, &image);
				return false;
			}

			SDL_free(fileData);
		}

		if (!ilConvertImage(IL_RGBA, IL_UNSIGNED_BYTE))
		{
			BB_ERROR("Could not convert texture: %s", path.c_str());
			ilDeleteImages(1, &image);
			return false;
		}

		// Apply import settings
		if (settings.flipX) iluMirror();
		if (settings.flipY) iluFlipImage();

		// Create Library directories
		std::filesystem::create_directories(
			libraryPath.parent_path(), error);

		if (error)
		{
			ilDeleteImages(1, &image);
			return false;
		}

		std::filesystem::create_directories(libraryPath.parent_path(), error);

		if (error || !ilSaveImage(libraryPath.string().c_str()))
		{
			BB_ERROR("Could not save texture: %s", libraryPath.string().c_str());
			ilDeleteImages(1, &image);
			return false;
		}

		ilDeleteImages(1, &image);

		return true;
	}

	bool Texture::GenerateLibrary()
	{
		std::filesystem::path assetsPath =
			std::filesystem::path(BIGBOX_PROJECT_ROOT) / "Assets";

		if (!std::filesystem::exists(assetsPath))
		{
			BB_ERROR("Assets folder does not exist: %s",
				assetsPath.string().c_str());
			return false;
		}

		std::filesystem::path libraryPath =
			std::filesystem::path(BIGBOX_PROJECT_ROOT) / "Library";

		std::unordered_set<std::string> expectedTextures;

		bool success = true;

		// Browse all files inside Assets
		for (const auto& entry :
			std::filesystem::recursive_directory_iterator(assetsPath))
		{
			if (!entry.is_regular_file())
				continue;

			std::string extension =
				entry.path().extension().string();

			std::transform(
				extension.begin(),
				extension.end(),
				extension.begin(),
				[](unsigned char c)
				{
					return static_cast<char>(std::tolower(c));
				});

			// Only import supported texture formats
			if (extension != ".png" &&
				extension != ".jpg" &&
				extension != ".jpeg" &&
				extension != ".dds" &&
				extension != ".tga" &&
				extension != ".bmp")
			{
				continue;
			}

			std::string path = entry.path().string();

			TextureImportSettings settings =
				LoadImportSettings(path);

			std::filesystem::path relativePath =
				std::filesystem::relative(entry.path(), assetsPath);

			std::filesystem::path libraryTexture =
				libraryPath / relativePath;

			libraryTexture.replace_extension(".png");

			if (!ImportToLibrary(path, settings))
			{
				BB_ERROR("Failed to import texture: %s",
					path.c_str());

				success = false;
			}
			else
			{
				expectedTextures.insert(
					libraryTexture.lexically_relative(libraryPath).generic_string());

				std::filesystem::path metaSource = path + ".meta";
				std::filesystem::path metaDestination =
					libraryTexture.string() + ".meta";

				std::error_code error;

				if (std::filesystem::exists(metaSource))
				{
					std::filesystem::copy_file(
						metaSource,
						metaDestination,
						std::filesystem::copy_options::overwrite_existing,
						error);

					if (error)
					{
						BB_ERROR("Could not copy texture metadata: %s",
							metaDestination.string().c_str());

						success = false;
					}
				}
				else
				{
					std::filesystem::remove(metaDestination, error);

					if (error)
						success = false;
				}
			}
		}

		// Remove only textures previously generated by BigBox
		if (success && std::filesystem::exists(libraryPath))
		{
			std::filesystem::path manifestPath =
				libraryPath / ".bigbox_texture_manifest";

			std::unordered_set<std::string> previousTextures;

			// Read the previous list of generated textures
			std::ifstream manifestFile(manifestPath);

			std::string texturePath;

			while (std::getline(manifestFile, texturePath))
			{
				if (!texturePath.empty())
					previousTextures.insert(texturePath);
			}

			manifestFile.close();

			// Remove textures that are no in Assets
			for (const std::string& oldTexture : previousTextures)
			{
				if (expectedTextures.find(oldTexture) != expectedTextures.end())
					continue;

				std::filesystem::path obsoleteTexture =
					libraryPath / oldTexture;

				std::error_code error;

				std::filesystem::remove(obsoleteTexture, error);

				if (error)
				{
					BB_ERROR("Could not remove obsolete texture: %s",
						obsoleteTexture.string().c_str());

					success = false;
				}

				// Remove its associated metadata too
				error.clear();

				std::filesystem::remove(
					obsoleteTexture.string() + ".meta", error);
			}

			// Save the updated list of generated textures
			if (success)
			{
				std::ofstream newManifest(manifestPath);

				if (newManifest.is_open())
				{
					for (const std::string& texture : expectedTextures)
						newManifest << texture << '\n';
				}
				else
				{
					BB_ERROR("Could not save texture manifest");
					success = false;
				}
			}
		}

		BB_LOG("Texture Library generation completed");

		return success;
	}

	std::shared_ptr<Texture> Texture::LoadFromFile(
		std::string path,
		const TextureImportSettings& settings)
	{
		std::string loadPath = path;
		TextureImportSettings loadSettings = settings;

		// Check whether the original texture belongs to Assets
		std::filesystem::path sourcePath =
			std::filesystem::absolute(path);

		std::filesystem::path assetsPath =
			std::filesystem::path(BIGBOX_PROJECT_ROOT) / "Assets";

		std::filesystem::path relativePath =
			sourcePath.lexically_relative(assetsPath);

		bool isAsset = !relativePath.empty()
			&& *relativePath.begin() != "..";

		// Generate and load the imported texture
		if (settings.useLibrary && isAsset)
		{
			if (ImportToLibrary(path, settings))
			{
				std::filesystem::path libraryPath =
					std::filesystem::path(BIGBOX_PROJECT_ROOT)
					/ "Library" / relativePath;

				libraryPath.replace_extension(".png");

				loadPath = libraryPath.string();

				// Flip is already applied during import
				loadSettings.flipX = false;
				loadSettings.flipY = false;
			}
		}

		// Check whether the texture is already loaded
		std::filesystem::path cachePath =
			std::filesystem::absolute(loadPath).lexically_normal();

		std::string cacheKey = cachePath.string();

		cacheKey += "_" + std::to_string(static_cast<int>(loadSettings.minFilter));
		cacheKey += "_" + std::to_string(static_cast<int>(loadSettings.magFilter));
		cacheKey += "_" + std::to_string(static_cast<int>(loadSettings.wrapMode));
		cacheKey += loadSettings.flipX ? "_1" : "_0";
		cacheKey += loadSettings.flipY ? "_1" : "_0";

		auto cachedTexture = s_textureCache.find(cacheKey);

		if (cachedTexture != s_textureCache.end())
		{
			if (std::shared_ptr<Texture> existingTexture =
				cachedTexture->second.lock())
			{
				return existingTexture;
			}
		}

		// Read the selected image
		size_t size = 0;
		void* data = SDL_LoadFile(loadPath.c_str(), &size);

		if (data == nullptr)
		{
			BB_ERROR("Texture: could not open '%s': %s",
				loadPath.c_str(), SDL_GetError());
			return nullptr;
		}

		std::shared_ptr<Texture> texture = LoadFromMemory(
			data,
			size,
			loadPath,
			FileUtils::GetExtension(loadPath),
			loadSettings);

		SDL_free(data);

		if (texture == nullptr)
			return nullptr;

		s_textureCache[cacheKey] = texture;

		// Apply OpenGL import settings
		texture->SetMinFilter(settings.minFilter);
		texture->SetMagFilter(settings.magFilter);
		texture->SetWrapMode(settings.wrapMode);

		return texture;
	}

	std::shared_ptr<Texture> Texture::LoadFromMemory(const void* data, size_t size, const std::string& name, const std::string& extension, const TextureImportSettings& settings)
	{
		const size_t dataHash = std::hash<std::string_view>{}(
			std::string_view(
				static_cast<const char*>(data), size));

		std::string cacheKey = "memory:" + name;
		cacheKey += "_" + std::to_string(dataHash);
		cacheKey += "_" + std::to_string(static_cast<int>(settings.minFilter));
		cacheKey += "_" + std::to_string(static_cast<int>(settings.magFilter));
		cacheKey += "_" + std::to_string(static_cast<int>(settings.wrapMode));
		cacheKey += settings.flipX ? "_1" : "_0";
		cacheKey += settings.flipY ? "_1" : "_0";

		auto cachedTexture = s_textureCache.find(cacheKey);

		if (cachedTexture != s_textureCache.end())
		{
			if (auto existingTexture = cachedTexture->second.lock())
				return existingTexture;
		}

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

		// Apply image flip
		if (settings.flipX) iluMirror();
		if (settings.flipY) iluFlipImage();

		const int width  = ilGetInteger(IL_IMAGE_WIDTH);
		const int height = ilGetInteger(IL_IMAGE_HEIGHT);

		std::shared_ptr<Texture> texture(new Texture(name, width, height, ilGetData()));
		ilDeleteImages(1, &image);

		BB_LOG("Texture loaded: '%s' (%dx%d)", name.c_str(), width, height);
		s_textureCache[cacheKey] = texture;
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
