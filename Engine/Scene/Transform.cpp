#include "Scene/Transform.h"


#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/euler_angles.hpp>


namespace BigBox {
	
	void Transform::SetTransformMatrix(const glm::mat4& matrix) {
		position = glm::vec3(matrix[3]);
		scale = glm::vec3(glm::length(glm::vec3(matrix[0])),
			glm::length(glm::vec3(matrix[1])),
			glm::length(glm::vec3(matrix[2])));

		//remove scale from the matrix to get a pure rotation matrix
		glm::mat4 rotationMatrix(1.0f);
		rotationMatrix[0] = glm::vec4(glm::vec3(matrix[0]) / scale.x, 0.0f);
		rotationMatrix[1] = glm::vec4(glm::vec3(matrix[1]) / scale.y, 0.0f);
		rotationMatrix[2] = glm::vec4(glm::vec3(matrix[2]) / scale.z, 0.0f);

		float x, y, z;
		glm::extractEulerAngleXYZ(rotationMatrix, x, y, z);
		rotation = glm::degrees(glm::vec3(x, y, z));
	}
} //namespace BigBox

