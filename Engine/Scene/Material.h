#pragma once

#include <memory>

#include <glm/glm.hpp>

namespace BigBox
{
	class Texture;

	struct Material
	{
		std::shared_ptr<Texture> albedo;
		glm::vec3 color{ 1.0f, 1.0f, 1.0f };
		bool useCheckers = false;
	};

}
