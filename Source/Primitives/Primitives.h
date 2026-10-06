#pragma once	

#include <glad/glad.h>
#include <glm/glm.hpp>

class Primitive
{
public:
	virtual ~Primitive();

	virtual void Draw(const glm::mat4& view,
					  const glm::mat4& projection) = 0;

	void SetPosition(const glm::vec3& position);
	void SetRotation(const glm::vec3& rotation);
	void SetScale(const glm::vec3& scale);	

protected:
	Primitive();

	glm::vec3 m_position{0.0f, 0.0f, 0.0f};
	glm::vec3 m_rotation{0.0f, 0.0f, 0.0f};
	glm::vec3 m_scale{1.0f, 1.0f, 1.0f};

	GLuint m_vao = 0;
	GLuint m_vbo = 0;
	GLuint m_ebo = 0;
	GLsizei m_indexCount = 0;
};