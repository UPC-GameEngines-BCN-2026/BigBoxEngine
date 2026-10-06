#include "Primitives/Primitives.h"

Primitive::Primitive()
{
}

Primitive::~Primitive()
{
	if(m_ebo != 0)
	{
		glDeleteBuffers(1, &m_ebo);
	}
	if(m_vbo != 0)
	{
		glDeleteBuffers(1, &m_vbo);
	}
	if(m_vao != 0)
	{
		glDeleteVertexArrays(1, &m_vao);
	}	
}

void Primitive::SetPosition(const glm::vec3& position)
{
	m_position = position;
}

void Primitive::SetRotation(const glm::vec3& rotation)
{
	m_rotation = rotation;
}

void Primitive::SetScale(const glm::vec3& scale)
{
	m_scale = scale;
}