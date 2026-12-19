#pragma once

#include <memory>
#include <string>

#include <nlohmann/json_fwd.hpp>

namespace BigBox
{
	class Mesh;

	struct MeshComponent
	{
		std::shared_ptr<Mesh> mesh;
		bool showVertexNormals = false;
		bool showFaceNormals = false;
		std::string path;
		std::string source;

		void Save(nlohmann::json& j) const;
		void Load(const nlohmann::json& j);
	};

}
