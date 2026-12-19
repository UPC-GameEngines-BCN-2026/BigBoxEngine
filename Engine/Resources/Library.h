#pragma once

#include <memory>
#include <string>
#include <vector>

#include "Render/Mesh.h"
#include "Render/Texture.h"
#include "Resources/ModelImporter.h"

namespace BigBox
{

	struct LoadedResource
	{
		std::string name;
		std::string path;
		long references = 0;
	};

	namespace Library
	{
		std::string GetModelPath(const std::string& source);
		std::string GetMeshPath(const std::string& modelSource, const std::string& meshName, int meshIndex);
		std::string GetTexturePath(const std::string& source);
		std::string GetEmbeddedTexturePath(const std::string& modelSource, const std::string& name);

		std::vector<LoadedResource> GetLoadedMeshes();
		std::vector<LoadedResource> GetLoadedTextures();

		bool SaveMesh(const std::string& path, const std::string& name, const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices,
					  bool hasNormals, bool hasTexCoords, bool hasColors);
		std::shared_ptr<Mesh> GetMesh(const std::string& path, const std::string& modelSource);

		void KeepMesh(const std::string& path, const std::shared_ptr<Mesh>& mesh);
		void KeepTexture(const std::shared_ptr<Texture>& texture);

		bool SaveTexture(Texture& texture, const std::string& path);
		std::shared_ptr<Texture> LoadTexture(const std::string& source);
		std::shared_ptr<Texture> GetTexture(const std::string& path, const std::string& source, TextureFilter minFilter, TextureFilter magFilter);

		bool SaveModel(const std::string& source, const std::vector<ImportedMesh>& meshes, bool missingTextures);
		bool LoadModel(const std::string& source, std::vector<ImportedMesh>& outMeshes);
	}

}
