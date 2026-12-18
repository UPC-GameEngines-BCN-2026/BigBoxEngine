#pragma once

#include <memory>
#include <string>

#include <glm/glm.hpp>
#include <nlohmann/json_fwd.hpp>

namespace BigBox
{
	class Texture;

	struct Material
	{
		std::shared_ptr<Texture> albedo;
		glm::vec3 color{ 1.0f, 1.0f, 1.0f };
		bool useCheckers = false;
		std::string path;
		std::string source;

		void Save(nlohmann::json& j) const;
		void Load(const nlohmann::json& j);
	};

}
