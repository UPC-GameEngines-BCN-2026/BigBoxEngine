#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace BigBox
{

	enum class TextureFilter
	{
		Nearest,
		Linear,
		NearestMipmapNearest,
		LinearMipmapNearest,
		NearestMipmapLinear,
		LinearMipmapLinear,
		Count
	};

	enum class TextureWrap
	{
		Repeat,
		ClampToEdge,
		MirroredRepeat
	};

	struct TextureImportSettings
	{
		TextureFilter minFilter = TextureFilter::LinearMipmapLinear;
		TextureFilter magFilter = TextureFilter::Linear;
		TextureWrap wrapMode = TextureWrap::Repeat;
		bool flipX = false;
		bool flipY = false;
		bool useLibrary = true;
	};

	const char* TextureFilterToName(TextureFilter filter);

	class Texture
	{
	public:
		static void InitLibrary();
		static void ShutdownLibrary();
		static int  GetLibraryVersion();

		static std::shared_ptr<Texture> LoadFromFile(std::string path, const TextureImportSettings& settings = {});
		static std::shared_ptr<Texture> LoadFromMemory(const void* data, size_t size, const std::string& name, const std::string& extension = "", const TextureImportSettings& settings = {});
		static TextureImportSettings LoadImportSettings(const std::string& path);
		static bool ImportToLibrary(const std::string& path, const TextureImportSettings& settings);
		static bool GenerateLibrary();

		static std::shared_ptr<Texture> LoadFromPixels(const std::string& name, int width, int height, const unsigned char* rgbaPixels);

		static std::shared_ptr<Texture> LoadFromPixels(const std::string& name, int width, int height, const unsigned char* rgbaPixels);

		static std::shared_ptr<Texture> CreateCheckers();

		~Texture();

		Texture(const Texture&) = delete;
		Texture& operator=(const Texture&) = delete;

		void Bind(unsigned int unit = 0) const;
		static void Unbind(unsigned int unit = 0);

		unsigned int GetId() const { return m_id; }
		int GetWidth() const { return m_width; }
		int GetHeight() const { return m_height; }
		const std::string& GetPath() const { return m_path; }
		const std::string& GetLibraryPath() const { return m_libraryPath; }
		void SetLibraryPath(const std::string& path) { m_libraryPath = path; }
		std::vector<unsigned char> ReadPixels() const;

		TextureFilter GetMinFilter() const { return m_minFilter; }
		TextureFilter GetMagFilter() const { return m_magFilter; }
		void SetMinFilter(TextureFilter filter);
		void SetMagFilter(TextureFilter filter);
		void SetWrapMode(TextureWrap mode);

	private:
		Texture(std::string path, int width, int height, const unsigned char* rgbaPixels);

		unsigned int m_id = 0;
		int m_width = 0;
		int m_height = 0;
		std::string m_path;
		std::string m_libraryPath;

		TextureFilter m_minFilter = TextureFilter::LinearMipmapLinear;
		TextureFilter m_magFilter = TextureFilter::Linear;
		TextureWrap m_wrapMode = TextureWrap::Repeat;
	};

}
