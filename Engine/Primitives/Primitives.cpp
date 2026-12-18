#include "Primitives/Primitives.h"
#include "Primitives/Cube.h"
#include "Primitives/Sphere.h"
#include "Primitives/Cylinder.h"
#include "Primitives/Pyramid.h"
#include "Shaders/Shader.h"
#include <glm/gtc/matrix_transform.hpp>

namespace BigBox
{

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

	void Primitive::DrawOutline(Shader* shader,
								const glm::mat4& model,
								const glm::mat4& view,
								const glm::mat4& projection)
	{
		// Save the current OpenGL state
		GLboolean cullingEnabled = glIsEnabled(GL_CULL_FACE); // Check if face culling is enabled
		GLint previousCullMode; // Store the previous cull mode
		glGetIntegerv(GL_CULL_FACE_MODE, &previousCullMode); // Get the current cull mode
		// Disable face culling to render the outline
		glm::mat4 outlineModel = glm::scale(  // Scale the model matrix for the outline
			 model, glm::vec3(1.05f)
		); 

		shader->Use();
		shader->SetMat4("model", outlineModel);
		shader->SetMat4("view", view);
		shader->SetMat4("projection", projection);
		shader->SetVec3("color", glm::vec3(1.0f, 0.0f, 1.0f)); 

		glEnable(GL_CULL_FACE); // Enable face culling
		glCullFace(GL_FRONT); // Cull front faces to render the outline

		glDepthMask(GL_FALSE); // Disable depth writing to ensure the outline is always visible

		glBindVertexArray(m_vao); // Bind the VAO for the primitive
		glDrawElements(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, nullptr); // Draw the outline using the index buffer
		glBindVertexArray(0); // Unbind the VAO

		glDepthMask(GL_TRUE); // Re-enable depth writing

		// Restore the previous OpenGL state
		glCullFace(previousCullMode);

		if (!cullingEnabled)
			glDisable(GL_CULL_FACE);
	}

	std::unique_ptr<Primitive> CreatePrimitive(PrimitiveType type)
	{
		if (type == PrimitiveType::Cube)
			return std::make_unique<Cube>();
		else if (type == PrimitiveType::Sphere)
			return std::make_unique<Sphere>();
		else if (type == PrimitiveType::Cylinder)
			return std::make_unique<Cylinder>();
		else if (type == PrimitiveType::Pyramid)
			return std::make_unique<Pyramid>();
		else
			return nullptr;
	}

	/*void Primitive::SetPosition(const glm::vec3& position)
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
	}*/

} // namespace BigBox
