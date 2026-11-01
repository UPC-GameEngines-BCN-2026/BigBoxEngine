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

	namespace ModelImporter
	{
		void InitLibrary();
		void ShutdownLibrary();

		bool Import(const std::string& path, std::vector<ImportedMesh>& outMeshes);
	}

}
