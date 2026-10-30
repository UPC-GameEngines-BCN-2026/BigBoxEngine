#include "Resources/ModelImporter.h"

#include <utility>

#include <assimp/DefaultLogger.hpp>
#include <assimp/Importer.hpp>
#include <assimp/LogStream.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <assimp/version.h>
#include <SDL3/SDL.h>

#include "Core/FileUtils.h"
#include "Render/Mesh.h"
#include "Render/Texture.h"

namespace BigBox
{

	static const unsigned int IMPORT_FLAGS =
		aiProcess_Triangulate |
		aiProcess_GenSmoothNormals |
		aiProcess_JoinIdenticalVertices |
		aiProcess_SortByPType;

	class SdlLogStream : public Assimp::LogStream
	{
	public:
		void write(const char* message) override
		{
			std::string text = message;
			while (!text.empty() && (text.back() == '\n' || text.back() == '\r'))
				text.pop_back();
			SDL_Log("[Assimp] %s", text.c_str());
		}
	};

	static std::shared_ptr<Mesh> CreateMesh(const aiMesh& source)
	{
		std::vector<Vertex> vertices;
		for (unsigned int i = 0; i < source.mNumVertices; i++)
		{
			Vertex vertex;
			vertex.position = glm::vec3(source.mVertices[i].x, source.mVertices[i].y, source.mVertices[i].z);

			if (source.HasNormals() == true)
				vertex.normal = glm::vec3(source.mNormals[i].x, source.mNormals[i].y, source.mNormals[i].z);

			if (source.HasTextureCoords(0) == true)
				vertex.texCoord = glm::vec2(source.mTextureCoords[0][i].x, source.mTextureCoords[0][i].y);

			if (source.HasVertexColors(0) == true)
			{
				aiColor4D color = source.mColors[0][i];
				vertex.color = glm::vec4(color.r, color.g, color.b, color.a);
			}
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

		SDL_Log("Mesh '%s': %u vertices, %u triangles%s%s%s", source.mName.C_Str(), source.mNumVertices,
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
				return Texture::LoadFromMemory(embedded->pcData, embedded->mWidth,
					std::string(texturePath.C_Str()) + " (embedded)", embedded->achFormatHint);

			SDL_Log("Embedded texture '%s' is not compressed, it is not supported yet", texturePath.C_Str());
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
				return Texture::LoadFromFile(candidate);
		}

		SDL_Log("Texture '%s' of material '%s' not found", original.c_str(), material.GetName().C_Str());
		return nullptr;
	}

	static void ProcessNode(const aiNode& node, const aiScene& scene, const std::string& fileName,
							std::vector<std::shared_ptr<Mesh>>& meshes,
							const std::vector<std::shared_ptr<Texture>>& textures,
							std::vector<ImportedMesh>& outMeshes)
	{
		for (unsigned int i = 0; i < node.mNumMeshes; ++i)
		{
			const unsigned int meshIndex = node.mMeshes[i];
			const aiMesh& source = *scene.mMeshes[meshIndex];
			if ((source.mPrimitiveTypes & aiPrimitiveType_TRIANGLE) == 0)
				continue;

			if (meshes[meshIndex] == nullptr)
				meshes[meshIndex] = CreateMesh(source);

			ImportedMesh imported;
			imported.name = node.mName.length > 0 ? node.mName.C_Str() : source.mName.C_Str();
			if (imported.name.empty())
				imported.name = fileName;
			imported.mesh = meshes[meshIndex];
			imported.texture = textures[source.mMaterialIndex];
			outMeshes.push_back(std::move(imported));
		}

		for (unsigned int i = 0; i < node.mNumChildren; ++i)
			ProcessNode(*node.mChildren[i], scene, fileName, meshes, textures, outMeshes);
	}

	void ModelImporter::InitLibrary()
	{
		Assimp::DefaultLogger::create(nullptr, Assimp::Logger::NORMAL, 0);
		Assimp::DefaultLogger::get()->attachStream(new SdlLogStream(),
			Assimp::Logger::Info | Assimp::Logger::Warn | Assimp::Logger::Err);

		SDL_Log("Assimp initialised (version %u.%u.%u)", aiGetVersionMajor(), aiGetVersionMinor(), aiGetVersionPatch());
	}

	void ModelImporter::ShutdownLibrary()
	{
		Assimp::DefaultLogger::kill();
	}

	bool ModelImporter::Import(const std::string& path, std::vector<ImportedMesh>& outMeshes)
	{
		SDL_Log("Importing model '%s'", path.c_str());

		Assimp::Importer importer;
		const aiScene* scene = importer.ReadFile(path, IMPORT_FLAGS);
		if (scene == nullptr || scene->mRootNode == nullptr || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) != 0)
		{
			SDL_Log("Could not import '%s': %s", path.c_str(), importer.GetErrorString());
			return false;
		}

		const std::string directory = FileUtils::GetDirectory(path);
		int numMeshes = scene->mNumMeshes;

		std::vector<std::shared_ptr<Texture>> textures(scene->mNumMaterials);
		for (unsigned int i = 0; i < scene->mNumMaterials; ++i)
			textures[i] = LoadMaterialTexture(*scene, *scene->mMaterials[i], directory);

		std::vector<std::shared_ptr<Mesh>> meshes(scene->mNumMeshes);
		const size_t previousCount = outMeshes.size();
		ProcessNode(*scene->mRootNode, *scene, FileUtils::GetFileNameWithoutExtension(path), meshes, textures, outMeshes);

		SDL_Log("Model '%s' imported: %u meshes, %u materials",
			FileUtils::GetFileName(path).c_str(), scene->mNumMeshes, scene->mNumMaterials);

		return outMeshes.size() > previousCount;
	}

}
