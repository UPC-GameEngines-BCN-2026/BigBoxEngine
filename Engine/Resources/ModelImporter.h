#pragma once

#include <memory>
#include <string>
#include <vector>

#include <glm/glm.hpp>

namespace BigBox
{

	class Mesh;
	class Texture;

	struct ImportedMesh //future change to ImportedMeshData to avoid confusion with MeshComponent?
	{
		std::string name;
		std::shared_ptr<Mesh> mesh;
		std::shared_ptr<Texture> texture;
		std::string meshPath;
		int material = 0;
		int parent = -1;
		glm::mat4 transform = glm::mat4(1.0f);
	};

	struct ModelImportSettings
	{
		float globalScale = 1.0f;
		int axis = 0; //0: Y Up, 1: Z Up
		bool ignoreCameras = false;
		bool ignoreLights = false;
		bool useLibrary = false;
	};

	namespace ModelImporter
	{
		void InitLibrary();
		void ShutdownLibrary();
		bool GenerateLibrary();

		ModelImportSettings LoadImportSettings(const std::string& path);

		bool Import(const std::string& path, std::vector<ImportedMesh>& outMeshes);
	}

}
