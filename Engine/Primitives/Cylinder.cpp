#include "Primitives/Cylinder.h"

#include "glm/gtc/matrix_transform.hpp"
#include "glm/gtc/constants.hpp"

#include <vector>
#include <cmath>

namespace BigBox
{

	Cylinder::Cylinder()
	{
		CreateMesh();
		m_shader = new Shader(VERTEX_SHADER_PATH,
							  FRAGMENT_SHADER_PATH);
	
	}

	Cylinder::~Cylinder()
	{
		delete m_shader;
		m_shader = nullptr;
	}

	void Cylinder::CreateMesh()
	{
		std::vector<float> vertices;
		std::vector<unsigned int> indices;

		const float radius = 0.5f;
		const float halfHeight = 0.5f;

		// Create vertices for the top and bottom circles of the cylinder
		for (int i = 0; i <= m_segments; ++i)
		{
			float angle =
				glm::two_pi<float>() *
				static_cast<float>(i) /
				static_cast<float>(m_segments);

			float x = radius * std::cos(angle);
			float z = radius * std::sin(angle);

			// Bottom vertices
			vertices.push_back(x);
			vertices.push_back(-halfHeight);
			vertices.push_back(z);

			// Top vertices
			vertices.push_back(x);
			vertices.push_back(halfHeight);
			vertices.push_back(z);
		}
		// Create centers for the top and bottom circles
		//Bottom 
		unsigned int bottomCenter =
			static_cast<unsigned int>(vertices.size() / 3);

		vertices.push_back(0.0f);
		vertices.push_back(-halfHeight);
		vertices.push_back(0.0f);
		//Top
		unsigned int topCenter =
			static_cast<unsigned int>(vertices.size() / 3);

		vertices.push_back(0.0f);
		vertices.push_back(halfHeight);
		vertices.push_back(0.0f);

		// Create indices for the top and bottom circles
		for (int i = 0; i < m_segments; ++i)
		{
			unsigned int bottomCurrent = i * 2;
			unsigned int topCurrent = bottomCurrent + 1;

			unsigned int bottomNext = (i + 1) * 2;
			unsigned int topNext = bottomNext + 1;

			indices.push_back(bottomCurrent);
			indices.push_back(bottomNext);
			indices.push_back(topNext);

			indices.push_back(bottomCurrent);
			indices.push_back(topNext);
			indices.push_back(topCurrent);
		}

		        // Create indices for the bottom and top caps
		for (int i = 0; i < m_segments; ++i)
		{
			unsigned int bottomCurrent = i * 2;
			unsigned int topCurrent = bottomCurrent + 1;

			unsigned int bottomNext = (i + 1) * 2;
			unsigned int topNext = bottomNext + 1;

			// Bottom cap: triangles facing downwards
			indices.push_back(bottomCenter);
			indices.push_back(bottomCurrent);
			indices.push_back(bottomNext);

			// Top cap: triangles facing upwards
			indices.push_back(topCenter);
			indices.push_back(topNext);
			indices.push_back(topCurrent);
		}

		m_indexCount = static_cast<GLsizei>(indices.size()); // Store the number of indices for rendering

		// Generate and bind the VAO, VBO, and EBO
		glGenVertexArrays(1, &m_vao);
		glGenBuffers(1, &m_vbo);
		glGenBuffers(1, &m_ebo);

		glBindVertexArray(m_vao);

		// Copy the vertex data to the GPU.
		glBindBuffer(GL_ARRAY_BUFFER, m_vbo);

		glBufferData(
			GL_ARRAY_BUFFER,
			vertices.size() * sizeof(float),
			vertices.data(),
			GL_STATIC_DRAW
		);

		// Copy the triangle indices to the GPU.
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);

		glBufferData(
			GL_ELEMENT_ARRAY_BUFFER,
			indices.size() * sizeof(unsigned int),
			indices.data(),
			GL_STATIC_DRAW
		);

		// Each vertex contains three values: X, Y, and Z.
		glVertexAttribPointer(
			0,
			3,
			GL_FLOAT,
			GL_FALSE,
			3 * sizeof(float),
			nullptr
		);

		glEnableVertexAttribArray(0);

		// Unbind the VAO to prevent accidental modification.
		glBindVertexArray(0);
	}

	void Cylinder::Draw(const glm::mat4& model, const glm::mat4& view, const glm::mat4& projection)
	{
		/*// Create the model matrix for the cylinder.
		glm::mat4 model = glm::mat4(1.0f);
		model = glm::translate(model, m_position);


		model = glm::rotate(
			model,
			glm::radians(m_rotation.x),
			glm::vec3(1.0f, 0.0f, 0.0f));

		model = glm::rotate(
			model,
			glm::radians(m_rotation.y),
			glm::vec3(0.0f, 1.0f, 0.0f));

		model = glm::rotate(
			model,
			glm::radians(m_rotation.z),
			glm::vec3(0.0f, 0.0f, 1.0f));

		model = glm::scale(model, m_scale);*/

		DrawOutline(m_shader, model, view, projection);

		// Use the shader program for rendering.
		m_shader->Use();

		m_shader->SetMat4("model", model);
		m_shader->SetMat4("view", view);
		m_shader->SetMat4("projection", projection);

		// Set the color of the cylinder to a greenish hue.
		m_shader->SetVec3(
			"color",
			glm::vec3(0.2f, 0.8f, 0.3f));

		glBindVertexArray(m_vao);

		glDrawElements(
			GL_TRIANGLES,
			m_indexCount,
			GL_UNSIGNED_INT,
			nullptr);

		glBindVertexArray(0);

	}

} // namespace BigBox
