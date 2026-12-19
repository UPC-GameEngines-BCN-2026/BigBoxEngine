#include "Resources/Library.h"

#include <cstdio>
#include <cstring>
#include <map>

#include <glm/gtc/type_ptr.hpp>

#include "Core/FileUtils.h"
#include "Core/JsonUtils.h"
#include "Core/Log.h"

namespace BigBox
{

	static const char* MODELS_FOLDER   = "Library/Model/";
	static const char* MESHES_FOLDER   = "Library/Meshes/";
	static const char* TEXTURES_FOLDER = "Library/Textures/";

	static const int MESH_FILE_ID    = 0x314D4242;
	static const int TEXTURE_FILE_ID = 0x31544242;
	static const int MODEL_VERSION   = 2;

	static std::map<std::string, std::weak_ptr<Mesh>> s_meshes;
	static std::map<std::string, std::vector<std::weak_ptr<Texture>>> s_textures;

	static std::string CleanName(const std::string& name)
	{
		std::string result = name;
		for (int i = 0; i < result.size(); i++)
		{
			char c = result[i];
			if (c == '<' || c == '>' || c == ':' || c == '"' || c == '/' || c == '\\' || c == '|' || c == '?' || c == '*' || (c >= 0 && c < 32))
				result[i] = '_';
		}
		return result;
	}

	static std::string HashText(const std::string& text)
	{
		unsigned int hash = 7;
		for (int i = 0; i < text.size(); i++)
			hash = hash * 31 + static_cast<unsigned char>(text[i]);

		char buffer[16];
		snprintf(buffer, sizeof(buffer), "%08x", hash);
		return buffer;
	}

	static void AddBytes(std::string& buffer, const void* data, size_t size)
	{
		buffer.append(static_cast<const char*>(data), size);
	}

	static bool ReadBytes(const std::string& buffer, size_t& position, void* out, size_t size)
	{
		if (size > buffer.size() - position)
			return false;
		if (size > 0)
			memcpy(out, buffer.data() + position, size);
		position += size;
		return true;
	}

	static void AddText(std::string& buffer, const std::string& text)
	{
		int size = static_cast<int>(text.size());
		AddBytes(buffer, &size, sizeof(size));
		AddBytes(buffer, text.data(), text.size());
	}

	static bool ReadText(const std::string& buffer, size_t& position, std::string& out)
	{
		int size = 0;
		if (ReadBytes(buffer, position, &size, sizeof(size)) == false)
			return false;
		if (size < 0 || size > buffer.size() - position)
			return false;
		out = buffer.substr(position, size);
		position += size;
		return true;
	}

	std::string Library::GetModelPath(const std::string& source)
	{
		return MODELS_FOLDER + CleanName(FileUtils::GetFileNameWithoutExtension(source)) + "_" + HashText(source) + ".model";
	}

	std::string Library::GetMeshPath(const std::string& modelSource, const std::string& meshName, int meshIndex)
	{
		std::string folder = CleanName(FileUtils::GetFileNameWithoutExtension(modelSource)) + "_" + HashText(modelSource);
		return MESHES_FOLDER + folder + "/" + CleanName(meshName) + "_" + std::to_string(meshIndex) + ".mesh";
	}

	std::string Library::GetTexturePath(const std::string& source)
	{
		return TEXTURES_FOLDER + CleanName(FileUtils::GetFileNameWithoutExtension(source)) + "_" + HashText(source) + ".tex";
	}

	std::string Library::GetEmbeddedTexturePath(const std::string& modelSource, const std::string& name)
	{
		return TEXTURES_FOLDER + CleanName(FileUtils::GetFileNameWithoutExtension(name)) + "_" + HashText(modelSource + name) + ".tex";
	}

	bool Library::SaveMesh(const std::string& path, const std::string& name, const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices,
						   bool hasNormals, bool hasTexCoords, bool hasColors)
	{
		int vertexCount = static_cast<int>(vertices.size());
		int indexCount = static_cast<int>(indices.size());
		int normals = hasNormals ? 1 : 0;
		int texCoords = hasTexCoords ? 1 : 0;
		int colors = hasColors ? 1 : 0;

		std::string buffer;
		AddBytes(buffer, &MESH_FILE_ID, sizeof(MESH_FILE_ID));
		AddBytes(buffer, &vertexCount, sizeof(vertexCount));
		AddBytes(buffer, &indexCount, sizeof(indexCount));
		AddBytes(buffer, &normals, sizeof(normals));
		AddBytes(buffer, &texCoords, sizeof(texCoords));
		AddBytes(buffer, &colors, sizeof(colors));
		AddText(buffer, name);
		AddBytes(buffer, vertices.data(), vertices.size() * sizeof(Vertex));
		AddBytes(buffer, indices.data(), indices.size() * sizeof(unsigned int));

		s_meshes.erase(path);

		if (FileUtils::SaveFile(path, buffer) == false)
		{
			BB_ERROR("Could not save the mesh '%s': %s", path.c_str(), SDL_GetError());
			return false;
		}
		return true;
	}

	static std::shared_ptr<Mesh> ReadMesh(const std::string& path)
	{
		std::string buffer;
		if (FileUtils::FileExists(path) == false || FileUtils::LoadTextFile(path.c_str(), buffer) == false)
			return nullptr;

		size_t position = 0;
		int id = 0;
		int vertexCount = 0;
		int indexCount = 0;
		int normals = 0;
		int texCoords = 0;
		int colors = 0;
		std::string name;

		bool ok = true;
		ok = ok && ReadBytes(buffer, position, &id, sizeof(id));
		ok = ok && ReadBytes(buffer, position, &vertexCount, sizeof(vertexCount));
		ok = ok && ReadBytes(buffer, position, &indexCount, sizeof(indexCount));
		ok = ok && ReadBytes(buffer, position, &normals, sizeof(normals));
		ok = ok && ReadBytes(buffer, position, &texCoords, sizeof(texCoords));
		ok = ok && ReadBytes(buffer, position, &colors, sizeof(colors));
		ok = ok && ReadText(buffer, position, name);

		if (ok == false || id != MESH_FILE_ID || vertexCount < 0 || indexCount < 0)
		{
			BB_ERROR("'%s' is not a valid mesh file", path.c_str());
			return nullptr;
		}

		size_t verticesSize = static_cast<size_t>(vertexCount) * sizeof(Vertex);
		size_t indicesSize = static_cast<size_t>(indexCount) * sizeof(unsigned int);
		if (buffer.size() - position != verticesSize + indicesSize)
		{
			BB_ERROR("The mesh file '%s' is incomplete", path.c_str());
			return nullptr;
		}

		std::vector<Vertex> vertices(vertexCount);
		std::vector<unsigned int> indices(indexCount);
		ReadBytes(buffer, position, vertices.data(), verticesSize);
		ReadBytes(buffer, position, indices.data(), indicesSize);

		for (int i = 0; i < indices.size(); i++)
		{
			if (indices[i] >= vertices.size())
			{
				BB_ERROR("The mesh file '%s' has wrong indices", path.c_str());
				return nullptr;
			}
		}

		return std::make_shared<Mesh>(name, vertices, indices, normals == 1, texCoords == 1, colors == 1);
	}

	static bool ReadModelFile(const std::string& source, nlohmann::json& out)
	{
		std::string path = Library::GetModelPath(source);
		if (FileUtils::FileExists(path) == false)
			return false;
		if (JsonUtils::LoadJsonFile(path.c_str(), out) == false)
			return false;

		long long time = 0;
		long long size = 0;
		if (FileUtils::GetFileStamp(source, time, size) == false)
			return false;
		if (JsonUtils::GetInt(out, "Version") != MODEL_VERSION)
			return false;
		if (JsonUtils::GetLong(out, "SourceTime") != time || JsonUtils::GetLong(out, "SourceSize") != size)
			return false;

		auto list = out.find("Meshes");
		if (list == out.end() || list->is_array() == false)
			return false;

		for (int i = 0; i < list->size(); i++)
		{
			std::string meshPath = JsonUtils::GetString((*list)[i], "Path");
			std::string texturePath = JsonUtils::GetString((*list)[i], "Texture");
			if (FileUtils::FileExists(meshPath) == false)
				return false;
			if (texturePath != "" && FileUtils::FileExists(texturePath) == false)
				return false;
		}
		return true;
	}

	std::shared_ptr<Mesh> Library::GetMesh(const std::string& path, const std::string& modelSource)
	{
		std::shared_ptr<Mesh> mesh = s_meshes[path].lock();
		if (mesh != nullptr)
			return mesh;

		bool sourceExists = FileUtils::FileExists(modelSource);
		nlohmann::json model;
		if (sourceExists == false || ReadModelFile(modelSource, model) == true)
			mesh = ReadMesh(path);

		if (mesh == nullptr && sourceExists == true)
		{
			std::vector<ImportedMesh> imported;
			ModelImporter::Import(modelSource, imported);
			mesh = ReadMesh(path);
		}

		if (mesh != nullptr)
			s_meshes[path] = mesh;
		return mesh;
	}

	void Library::KeepMesh(const std::string& path, const std::shared_ptr<Mesh>& mesh)
	{
		s_meshes[path] = mesh;
	}

	void Library::KeepTexture(const std::shared_ptr<Texture>& texture)
	{
		std::vector<std::weak_ptr<Texture>>& loaded = s_textures[texture->GetLibraryPath()];
		for (int i = 0; i < loaded.size(); i++)
		{
			if (loaded[i].lock() == texture)
				return;
		}
		loaded.push_back(texture);
	}

	bool Library::SaveTexture(Texture& texture, const std::string& path)
	{
		long long time = 0;
		long long size = 0;
		FileUtils::GetFileStamp(texture.GetPath(), time, size);

		int width = texture.GetWidth();
		int height = texture.GetHeight();
		std::vector<unsigned char> pixels = texture.ReadPixels();

		std::string buffer;
		AddBytes(buffer, &TEXTURE_FILE_ID, sizeof(TEXTURE_FILE_ID));
		AddBytes(buffer, &width, sizeof(width));
		AddBytes(buffer, &height, sizeof(height));
		AddBytes(buffer, &time, sizeof(time));
		AddBytes(buffer, &size, sizeof(size));
		AddText(buffer, texture.GetPath());
		AddBytes(buffer, pixels.data(), pixels.size());

		texture.SetLibraryPath(path);

		if (FileUtils::SaveFile(path, buffer) == false)
		{
			BB_ERROR("Could not save the texture '%s': %s", path.c_str(), SDL_GetError());
			return false;
		}
		return true;
	}

	static std::shared_ptr<Texture> ReadTexture(const std::string& path, const std::string& source)
	{
		std::string buffer;
		if (FileUtils::FileExists(path) == false || FileUtils::LoadTextFile(path.c_str(), buffer) == false)
			return nullptr;

		size_t position = 0;
		int id = 0;
		int width = 0;
		int height = 0;
		long long time = 0;
		long long size = 0;
		std::string name;

		bool ok = true;
		ok = ok && ReadBytes(buffer, position, &id, sizeof(id));
		ok = ok && ReadBytes(buffer, position, &width, sizeof(width));
		ok = ok && ReadBytes(buffer, position, &height, sizeof(height));
		ok = ok && ReadBytes(buffer, position, &time, sizeof(time));
		ok = ok && ReadBytes(buffer, position, &size, sizeof(size));
		ok = ok && ReadText(buffer, position, name);

		if (ok == false || id != TEXTURE_FILE_ID || width <= 0 || height <= 0 || width > 65536 || height > 65536)
		{
			BB_ERROR("'%s' is not a valid texture file", path.c_str());
			return nullptr;
		}
		if (buffer.size() - position != static_cast<size_t>(width) * static_cast<size_t>(height) * 4)
		{
			BB_ERROR("The texture file '%s' is incomplete", path.c_str());
			return nullptr;
		}

		long long sourceTime = 0;
		long long sourceSize = 0;
		if (FileUtils::GetFileStamp(source, sourceTime, sourceSize) == true)
		{
			if (sourceTime != time || sourceSize != size)
				return nullptr;
		}

		std::shared_ptr<Texture> texture = Texture::LoadFromPixels(name, width, height, reinterpret_cast<const unsigned char*>(buffer.data() + position));
		texture->SetLibraryPath(path);
		return texture;
	}

	std::shared_ptr<Texture> Library::LoadTexture(const std::string& source)
	{
		// Textures with a .meta file (Assets window import settings) skip the .tex cache
		if (FileUtils::FileExists(source + ".meta"))
			return Texture::LoadFromFile(source, Texture::LoadImportSettings(source));

		std::string path = GetTexturePath(source);
		std::shared_ptr<Texture> texture = ReadTexture(path, source);
		if (texture != nullptr)
			return texture;

		texture = Texture::LoadFromFile(source);
		if (texture != nullptr)
			SaveTexture(*texture, path);
		return texture;
	}

	static std::shared_ptr<Texture> FindTexture(const std::string& path, const std::string& source)
	{
		if (FileUtils::FileExists(source))
			return Library::LoadTexture(source);
		return ReadTexture(path, source);
	}

	std::shared_ptr<Texture> Library::GetTexture(const std::string& path, const std::string& source, TextureFilter minFilter, TextureFilter magFilter)
	{
		std::vector<std::weak_ptr<Texture>>& loaded = s_textures[path];
		for (int i = 0; i < loaded.size(); i++)
		{
			std::shared_ptr<Texture> texture = loaded[i].lock();
			if (texture != nullptr && texture->GetMinFilter() == minFilter && texture->GetMagFilter() == magFilter)
				return texture;
		}

		std::shared_ptr<Texture> texture = FindTexture(path, source);
		if (texture == nullptr)
			return nullptr;

		texture->SetMinFilter(minFilter);
		texture->SetMagFilter(magFilter);
		loaded.push_back(texture);
		return texture;
	}

	std::vector<LoadedResource> Library::GetLoadedMeshes()
	{
		std::vector<LoadedResource> result;
		for (auto it = s_meshes.begin(); it != s_meshes.end();)
		{
			std::shared_ptr<Mesh> mesh = it->second.lock();
			if (mesh == nullptr)            // nobody uses it anymore, it was freed
			{
				it = s_meshes.erase(it);
				continue;
			}
			LoadedResource r;
			r.name = mesh->GetName();
			r.path = it->first;
			r.references = mesh.use_count() - 1;   // -1: our own 'mesh' copy here
			result.push_back(r);
			++it;
		}
		return result;
	}

	std::vector<LoadedResource> Library::GetLoadedTextures()
	{
		std::vector<LoadedResource> result;
		for (auto it = s_textures.begin(); it != s_textures.end();) {
			// it->first  = library path (.tex file)
			// it->second = every loaded copy of that texture (one per filter combination)
			std::vector<std::weak_ptr<Texture>>& loaded = it->second;

			for (int i = 0; i < loaded.size();) {
				std::shared_ptr<Texture> texture = loaded[i].lock();
				if (texture == nullptr) {
					loaded.erase(loaded.begin() + i);
					continue;
				}

				LoadedResource r;
				r.name = FileUtils::GetFileName(texture->GetPath());
				r.path = it->first;
				r.references = texture.use_count() - 1;
				result.push_back(r);
				i++;
			}
			if (loaded.empty())
				it = s_textures.erase(it);
			else
				++it;
		}
		return result;
	}

	bool Library::SaveModel(const std::string& source, const std::vector<ImportedMesh>& meshes, bool missingTextures)
	{
		long long time = 0;
		long long size = 0;
		FileUtils::GetFileStamp(source, time, size);

		nlohmann::json file;
		file["Version"] = MODEL_VERSION;
		file["Source"] = source;
		file["SourceTime"] = time;
		file["SourceSize"] = size;
		file["MissingTextures"] = missingTextures;

		nlohmann::json list = nlohmann::json::array();
		for (int i = 0; i < meshes.size(); i++)
		{
			nlohmann::json j;
			j["Name"] = meshes[i].name;
			j["Path"] = meshes[i].meshPath;
			j["Parent"] = meshes[i].parent;
			j["Material"] = meshes[i].material;
			j["Transform"] = JsonUtils::FloatsToJson(glm::value_ptr(meshes[i].transform), 16);
			if (meshes[i].texture != nullptr)
			{
				j["Texture"] = meshes[i].texture->GetLibraryPath();
				j["TextureSource"] = meshes[i].texture->GetPath();
			}
			list.push_back(j);
		}
		file["Meshes"] = list;

		std::string path = GetModelPath(source);
		if (FileUtils::SaveFile(path, JsonUtils::ToText(file)) == false)
		{
			BB_ERROR("Could not save the model '%s': %s", path.c_str(), SDL_GetError());
			return false;
		}
		return true;
	}

	bool Library::LoadModel(const std::string& source, std::vector<ImportedMesh>& outMeshes)
	{
		nlohmann::json file;
		if (ReadModelFile(source, file) == false)
			return false;
		if (JsonUtils::GetBool(file, "MissingTextures") == true)
			return false;

		std::vector<ImportedMesh> result;
		std::map<int, std::shared_ptr<Texture>> textures;
		const nlohmann::json& list = file["Meshes"];

		for (int i = 0; i < list.size(); i++)
		{
			ImportedMesh imported;
			imported.name = JsonUtils::GetString(list[i], "Name");
			imported.meshPath = JsonUtils::GetString(list[i], "Path");
			imported.material = JsonUtils::GetInt(list[i], "Material");
			imported.parent = JsonUtils::GetInt(list[i], "Parent", -1);
			JsonUtils::GetFloats(list[i], "Transform", glm::value_ptr(imported.transform), 16);

			imported.mesh = s_meshes[imported.meshPath].lock(); 
			if (imported.mesh == nullptr)                       
				imported.mesh = ReadMesh(imported.meshPath);    
			if (imported.mesh == nullptr)                       
				return false;                                   
			s_meshes[imported.meshPath] = imported.mesh;

			std::string texturePath = JsonUtils::GetString(list[i], "Texture");
			if (texturePath != "")
			{
				if (textures[imported.material] == nullptr)
					textures[imported.material] = FindTexture(texturePath, JsonUtils::GetString(list[i], "TextureSource"));
				if (textures[imported.material] == nullptr)
					return false;
				imported.texture = textures[imported.material];
			}
			result.push_back(imported);
		}

		if (result.empty())
			return false;

		outMeshes = result;
		BB_LOG("Model '%s' read from '%s'", FileUtils::GetFileName(source).c_str(), GetModelPath(source).c_str());
		return true;
	}

}
