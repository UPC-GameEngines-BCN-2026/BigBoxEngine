#include "Resources/ModelImporter.h"

#include <utility>

#include <assimp/DefaultLogger.hpp>
#include <assimp/Importer.hpp>
#include <assimp/LogStream.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <assimp/version.h>
#include <SDL3/SDL.h>
#include <filesystem>
#include <algorithm>
#include <assimp/config.h>

#include "Core/FileUtils.h"
#include "Render/Mesh.h"
#include "Render/Texture.h"
#include "Core/Log.h"

#ifndef BIGBOX_PROJECT_ROOT
#define BIGBOX_PROJECT_ROOT "."
#endif

namespace BigBox
{

	static const unsigned int IMPORT_FLAGS =
		aiProcess_Triangulate |
		aiProcess_GenSmoothNormals |
		aiProcess_JoinIdenticalVertices |
		aiProcess_SortByPType;

	class ConsoleLogStream : public Assimp::LogStream
	{
	public:
		explicit ConsoleLogStream(LogLevel level) : m_level(level) {}

		void write(const char* message) override
		{
			std::string text = message;
			while (!text.empty() && (text.back() == '\n' || text.back() == '\r'))
				text.pop_back();
			Log::Add(m_level, "[Assimp] %s", text.c_str());
		}
	private:
		LogLevel m_level;
	};

	static std::shared_ptr<Mesh> CreateMesh(const aiMesh& source, float globalScale, int axis)
	{
		std::vector<Vertex> vertices;
		for (unsigned int i = 0; i < source.mNumVertices; i++)
		{
			Vertex vertex;
			glm::vec3 position(
				source.mVertices[i].x,
				source.mVertices[i].y,
				source.mVertices[i].z);

			//Convert Z Up to Y Up
			if (axis == 1)
			{
				position = glm::vec3(
					position.x,
					position.z,
					-position.y);
			}

			vertex.position = position * globalScale;

			if (source.HasNormals() == true)
				vertex.normal = glm::vec3(source.mNormals[i].x, source.mNormals[i].y, source.mNormals[i].z);

			if (source.HasTextureCoords(0) == true)
				vertex.texCoord = glm::vec2(source.mTextureCoords[0][i].x, source.mTextureCoords[0][i].y);

			if (source.HasVertexColors(0) == true)
			{
				aiColor4D color = source.mColors[0][i];
				vertex.color = glm::vec4(color.r, color.g, color.b, color.a);
			}
			vertex.position = position * globalScale;
			vertices.push_back(vertex);
		}

		std::vector<unsigned int> indices;
		for (unsigned int i = 0; i < source.mNumFaces; i++)
		{
			aiFace face = source.mFaces[i];
			if (face.mNumIndices != 3)
				continue;
			indices.push_back(face.mIndices[0]);
			indices.push_back(face.mIndices[1]);
			indices.push_back(face.mIndices[2]);
		}

		BB_LOG("Mesh '%s': %u vertices, %u triangles%s%s%s", source.mName.C_Str(), source.mNumVertices,
			static_cast<unsigned int>(indices.size() / 3),
			source.HasNormals() ? ", normals" : "",
			source.HasTextureCoords(0) ? ", uvs" : "",
			source.HasVertexColors(0) ? ", colors" : "");

		return std::make_shared<Mesh>(source.mName.C_Str(), vertices, indices,
			source.HasNormals(), source.HasTextureCoords(0), source.HasVertexColors(0));
	}

	static std::shared_ptr<Texture> LoadMaterialTexture(const aiScene& scene, const aiMaterial& material, const std::string& modelDirectory)
	{
		aiString texturePath;
		if (material.GetTexture(aiTextureType_DIFFUSE, 0, &texturePath) != AI_SUCCESS &&
			material.GetTexture(aiTextureType_BASE_COLOR, 0, &texturePath) != AI_SUCCESS)
			return nullptr;

		if (const aiTexture* embedded = scene.GetEmbeddedTexture(texturePath.C_Str()))
		{
			if (embedded->mHeight == 0)
				return Texture::LoadFromMemory(
					embedded->pcData, 
					embedded->mWidth,
					std::string(texturePath.C_Str()) + " (embedded)", 
					embedded->achFormatHint,
					TextureImportSettings{});

			BB_WARN("Embedded texture '%s' is not compressed, it is not supported yet", texturePath.C_Str());
			return nullptr;
		}

		std::string original = texturePath.C_Str();
		std::string candidates[] = {
			original,
			modelDirectory + original,
			modelDirectory + FileUtils::GetFileName(original)
		};

		for (std::string candidate : candidates)
		{
			if (FileUtils::FileExists(candidate))
			{
				TextureImportSettings settings = 
					Texture::LoadImportSettings(candidate);

				return Texture::LoadFromFile(candidate, settings);

			}
		}

		BB_WARN("Texture '%s' of material '%s' not found", original.c_str(), material.GetName().C_Str());
		return nullptr;
	}

	static void ProcessNode(const aiNode& node, const aiScene& scene, const std::string& fileName,
							std::vector<std::shared_ptr<Mesh>>& meshes,
							const std::vector<std::shared_ptr<Texture>>& textures,
							std::vector<ImportedMesh>& outMeshes,
							float globalScale,
							int axis)
	{
		for (unsigned int i = 0; i < node.mNumMeshes; ++i)
		{
			const unsigned int meshIndex = node.mMeshes[i];
			const aiMesh& source = *scene.mMeshes[meshIndex];
			if ((source.mPrimitiveTypes & aiPrimitiveType_TRIANGLE) == 0)
				continue;

			if (meshes[meshIndex] == nullptr)
				meshes[meshIndex] = CreateMesh(source, globalScale, axis);

			ImportedMesh imported;
			imported.name = node.mName.length > 0 ? node.mName.C_Str() : source.mName.C_Str();
			if (imported.name.empty())
				imported.name = fileName;
			imported.mesh = meshes[meshIndex];
			imported.texture = textures[source.mMaterialIndex];
			outMeshes.push_back(std::move(imported));
		}

		for (unsigned int i = 0; i < node.mNumChildren; ++i)
			ProcessNode(*node.mChildren[i], scene, fileName, meshes, textures, outMeshes, globalScale, axis);
	}

	void ModelImporter::InitLibrary()
	{
		Assimp::DefaultLogger::create(nullptr, Assimp::Logger::NORMAL, 0);
		Assimp::DefaultLogger::get()->attachStream(new ConsoleLogStream(LogLevel::Info), Assimp::Logger::Info);
		Assimp::DefaultLogger::get()->attachStream(new ConsoleLogStream(LogLevel::Warning), Assimp::Logger::Warn);
		Assimp::DefaultLogger::get()->attachStream(new ConsoleLogStream(LogLevel::Error), Assimp::Logger::Err);

		BB_LOG("Assimp initialised (version %u.%u.%u)", aiGetVersionMajor(), aiGetVersionMinor(), aiGetVersionPatch());
	}

	void ModelImporter::ShutdownLibrary()
	{
		Assimp::DefaultLogger::kill();
	}

	bool ModelImporter::GenerateLibrary()
	{
		namespace fs = std::filesystem;

		const fs::path assetsPath =
			fs::path(BIGBOX_PROJECT_ROOT) / "Assets";

		const fs::path libraryPath =
			fs::path(BIGBOX_PROJECT_ROOT) / "Library";

		if (!fs::exists(assetsPath))
		{
			BB_ERROR("Assets folder does not exist");
			return false;
		}

		bool success = true;

		for (const auto& entry : fs::recursive_directory_iterator(assetsPath))
		{
			if (!entry.is_regular_file())
				continue;

			std::string extension = entry.path().extension().string();

			std::transform(extension.begin(), extension.end(),
				extension.begin(),
				[](unsigned char c) { return static_cast<char>(std::tolower(c)); });

			if (extension != ".fbx" &&
				extension != ".obj" &&
				extension != ".gltf" &&
				extension != ".glb" &&
				extension != ".dae" &&
				extension != ".3ds")
				continue;

			fs::path relativePath = fs::relative(entry.path(), assetsPath);
			fs::path destination = libraryPath / relativePath;

			std::error_code error;

			fs::create_directories(destination.parent_path(), error);

			if (!error)
			{
				fs::copy_file(entry.path(), destination,
					fs::copy_options::overwrite_existing, error);
			}

			if (error)
			{
				BB_ERROR("Could not generate model in Library: %s",
					entry.path().string().c_str());
				success = false;
				continue;
			}

			fs::path metaSource = entry.path().string() + ".meta";

			if (fs::exists(metaSource))
			{
				fs::copy_file(metaSource, destination.string() + ".meta",
					fs::copy_options::overwrite_existing, error);

				if (error)
					success = false;
			}
		}

		BB_LOG("Model Library generation completed");

		return success;
	}

	bool ModelImporter::Import(const std::string& path, std::vector<ImportedMesh>& outMeshes, const ModelImportSettings& settings)
	{
		BB_LOG("Importing model '%s'", path.c_str());

		Assimp::Importer importer;

		unsigned int importFlags = IMPORT_FLAGS;
		unsigned int componentsToRemove = 0;

		if (settings.ignoreCameras)
			componentsToRemove |= aiComponent_CAMERAS;

		if (settings.ignoreLights)
			componentsToRemove |= aiComponent_LIGHTS;

		if (componentsToRemove != 0)
		{
			importer.SetPropertyInteger(
				AI_CONFIG_PP_RVC_FLAGS,
				componentsToRemove);

			importFlags |= aiProcess_RemoveComponent;
		}

		const aiScene* scene = importer.ReadFile(path, importFlags);

		if (scene == nullptr || scene->mRootNode == nullptr || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) != 0)
		{
			BB_ERROR("Could not import '%s': %s", path.c_str(), importer.GetErrorString());
			return false;
		}

		const std::string directory = FileUtils::GetDirectory(path);
		int numMeshes = scene->mNumMeshes;

		std::vector<std::shared_ptr<Texture>> textures(scene->mNumMaterials);
		for (unsigned int i = 0; i < scene->mNumMaterials; ++i)
			textures[i] = LoadMaterialTexture(*scene, *scene->mMaterials[i], directory);

		std::vector<std::shared_ptr<Mesh>> meshes(scene->mNumMeshes);
		const size_t previousCount = outMeshes.size();
		ProcessNode(*scene->mRootNode, *scene, FileUtils::GetFileNameWithoutExtension(path), meshes, textures, outMeshes, settings.globalScale, settings.axis);

		BB_LOG("Model '%s' imported: %u meshes, %u materials",
			FileUtils::GetFileName(path).c_str(), scene->mNumMeshes, scene->mNumMaterials);

		return outMeshes.size() > previousCount;
	}

}
