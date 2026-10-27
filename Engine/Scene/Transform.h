#pragma once
#include <glm/glm.hpp>

namespace BigBox {
	struct Transform {
		glm::vec3 position;
		glm::vec3 rotation; // Euler angles in degrees
		glm::vec3 scale;
		Transform()
			: position(0.0f, 0.0f, 0.0f),
			  rotation(0.0f, 0.0f, 0.0f),
			scale(1.0f, 1.0f, 1.0f) {
		} // Default constructor and value initialization
	};
}