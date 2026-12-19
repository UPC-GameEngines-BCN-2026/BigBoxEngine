#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <nlohmann/json_fwd.hpp>

namespace BigBox {
	struct Transform {
		glm::vec3 position;
		glm::vec3 rotation; // Euler angles in degrees
		glm::vec3 scale;
		Transform() :	position(0.0f, 0.0f, 0.0f),
						rotation(0.0f, 0.0f, 0.0f),
						scale(1.0f, 1.0f, 1.0f) {
		} // Default constructor and value initialization

		glm::mat4 GetMatrix() const {
			glm::mat4 model = glm::translate(glm::mat4(1.0f), position);
			model = glm::rotate(model, glm::radians(rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
			model = glm::rotate(model, glm::radians(rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
			model = glm::rotate(model, glm::radians(rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
			return glm::scale(model, scale);
		}

		void SetTransformMatrix(const glm::mat4& matrix);

		void Save(nlohmann::json& j) const;
		void Load(const nlohmann::json& j);
	};
}
