#pragma once

#include <memory>
#include <string>
#include <vector>

namespace BigBox
{

	class Mesh;
	class Texture;

	struct ImportedMesh
	{
		std::string name;
		std::shared_ptr<Mesh> mesh;
		std::shared_ptr<Texture> texture;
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

		bool Import(const std::string& path,
			std::vector<ImportedMesh>& outMeshes,
			const ModelImportSettings& settings = {});
	}

}
