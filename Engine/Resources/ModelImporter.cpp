#include "Resources/ModelImporter.h"

#include <utility>

#include <assimp/DefaultLogger.hpp>
#include <assimp/Importer.hpp>
#include <assimp/LogStream.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <assimp/version.h>
#include <assimp/config.h>
#include <SDL3/SDL.h>

#include "Core/FileUtils.h"
#include "Render/Mesh.h"
#include "Render/Texture.h"
#include "Core/Log.h"
#include "Resources/Library.h"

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

	static std::shared_ptr<Mesh> CreateMesh(const aiMesh& source, const std::string& libraryPath)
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

		BB_LOG("Mesh '%s': %u vertices, %u triangles%s%s%s", source.mName.C_Str(), source.mNumVertices,
			static_cast<unsigned int>(indices.size() / 3),
			source.HasNormals() ? ", normals" : "",
			source.HasTextureCoords(0) ? ", uvs" : "",
			source.HasVertexColors(0) ? ", colors" : "");

		Library::SaveMesh(libraryPath, source.mName.C_Str(), vertices, indices,
			source.HasNormals(), source.HasTextureCoords(0), source.HasVertexColors(0));

		return std::make_shared<Mesh>(source.mName.C_Str(), vertices, indices,
			source.HasNormals(), source.HasTextureCoords(0), source.HasVertexColors(0));
	}

	static std::shared_ptr<Texture> LoadMaterialTexture(const aiScene& scene, const aiMaterial& material, const std::string& modelPath, bool& outMissing)
	{
		const std::string modelDirectory = FileUtils::GetDirectory(modelPath);
		aiString texturePath;
		if (material.GetTexture(aiTextureType_DIFFUSE, 0, &texturePath) != AI_SUCCESS &&
			material.GetTexture(aiTextureType_BASE_COLOR, 0, &texturePath) != AI_SUCCESS)
			return nullptr;

		if (const aiTexture* embedded = scene.GetEmbeddedTexture(texturePath.C_Str()))
		{
			if (embedded->mHeight == 0)
			{
				std::string name = std::string(texturePath.C_Str()) + " (embedded)";
				std::shared_ptr<Texture> texture = Texture::LoadFromMemory(embedded->pcData, embedded->mWidth,
					name, embedded->achFormatHint);
				if (texture != nullptr)
					Library::SaveTexture(*texture, Library::GetEmbeddedTexturePath(modelPath, name));
				return texture;
			}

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
				return Library::LoadTexture(candidate);
		}

		outMissing = true;
		BB_WARN("Texture '%s' of material '%s' not found", original.c_str(), material.GetName().C_Str());
		return nullptr;
	}

	static glm::mat4 ToGlm(const aiMatrix4x4& m)
	{
		return glm::mat4(
			m.a1, m.b1, m.c1, m.d1,
			m.a2, m.b2, m.c2, m.d2,
			m.a3, m.b3, m.c3, m.d3,
			m.a4, m.b4, m.c4, m.d4);
	}

	static void ProcessNode(const aiNode& node, const aiScene& scene, const std::string& modelPath, int parentIndex,
							std::vector<std::shared_ptr<Mesh>>& meshes, const std::vector<std::shared_ptr<Texture>>& textures, std::vector<ImportedMesh>& outMeshes)
	{
		ImportedMesh nodeEntry;
		nodeEntry.name = node.mName.length > 0 ? node.mName.C_Str() : FileUtils::GetFileNameWithoutExtension(modelPath);

		nodeEntry.parent = parentIndex;
		nodeEntry.transform = ToGlm(node.mTransformation);
		const int nodeIndex = static_cast<int>(outMeshes.size());
		outMeshes.push_back(nodeEntry);

		for (unsigned int i = 0; i < node.mNumMeshes; ++i)
		{
			const unsigned int meshIndex = node.mMeshes[i];
			const aiMesh& source = *scene.mMeshes[meshIndex];
			if ((source.mPrimitiveTypes & aiPrimitiveType_TRIANGLE) == 0)
				continue;

			const std::string meshPath = Library::GetMeshPath(modelPath, source.mName.C_Str(), meshIndex);
			if (meshes[meshIndex] == nullptr)
				meshes[meshIndex] = CreateMesh(source, meshPath);

			ImportedMesh* target;
			if (node.mNumMeshes == 1)
				target = &outMeshes[nodeIndex]; // single mesh: put it on the node itself
			else {
				ImportedMesh child; // several meshes: one child per mesh, identity transform
				child.name = source.mName.length > 0 ? source.mName.C_Str() : nodeEntry.name;
				child.parent = nodeIndex;
				outMeshes.push_back(child);
				target = &outMeshes.back();
			}
			target->mesh = meshes[meshIndex];
			target->meshPath = meshPath;
			target->material = source.mMaterialIndex;
			target->texture = textures[source.mMaterialIndex];
		}

		for (unsigned int i = 0; i < node.mNumChildren; ++i)
			ProcessNode(*node.mChildren[i], scene, modelPath, nodeIndex, meshes, textures, outMeshes);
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

	bool ModelImporter::Import(const std::string& path, std::vector<ImportedMesh>& outMeshes)
	{
		BB_LOG("Importing model '%s'", path.c_str());

		Assimp::Importer importer;
		importer.SetPropertyBool(AI_CONFIG_IMPORT_FBX_PRESERVE_PIVOTS, false);
		const aiScene* scene = importer.ReadFile(path, IMPORT_FLAGS);
		if (scene == nullptr || scene->mRootNode == nullptr || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) != 0)
		{
			BB_ERROR("Could not import '%s': %s", path.c_str(), importer.GetErrorString());
			return false;
		}

		bool missingTextures = false;
		int numMeshes = scene->mNumMeshes;

		std::vector<std::shared_ptr<Texture>> textures(scene->mNumMaterials);
		for (unsigned int i = 0; i < scene->mNumMaterials; ++i)
			textures[i] = LoadMaterialTexture(*scene, *scene->mMaterials[i], path, missingTextures);

		std::vector<std::shared_ptr<Mesh>> meshes(scene->mNumMeshes);
		const size_t previousCount = outMeshes.size();
		ProcessNode(*scene->mRootNode, *scene, path, -1, meshes, textures, outMeshes);

		std::vector<ImportedMesh> newMeshes(outMeshes.begin() + previousCount, outMeshes.end());
		Library::SaveModel(path, newMeshes, missingTextures);

		BB_LOG("Model '%s' imported: %u meshes, %u materials",
			FileUtils::GetFileName(path).c_str(), scene->mNumMeshes, scene->mNumMaterials);

		return outMeshes.size() > previousCount;
	}

}
