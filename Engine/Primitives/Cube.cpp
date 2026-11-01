#include"Primitives/Cube.h"

#include <glm/gtc/matrix_transform.hpp>

namespace BigBox
{

	Cube::Cube()
	{
		CreateMesh();

		m_shader = new Shader(
			VERTEX_SHADER_PATH,
			FRAGMENT_SHADER_PATH
		);
	}

	Cube::~Cube()
	{
		delete m_shader;
		m_shader = nullptr;
	}

	void Cube::CreateMesh()
	{
		const float vertices[] = {
			//Front face
			-0.5f, -0.5f, 0.5f,
				0.5f, -0.5f, 0.5f,
				0.5f, 0.5f, 0.5f,
				-0.5f, 0.5f, 0.5f,

				//Back face
				-0.5f, -0.5f, -0.5f,
				0.5f, -0.5f, -0.5f,
				0.5f, 0.5f, -0.5f,
				-0.5f, 0.5f, -0.5f,
		};

		const unsigned int indices[] = {
			//Front face
			0, 1, 2,
			2, 3, 0,
			//Back face
			5, 4, 7,
			7, 6, 5,
			//Left face
			4, 0, 3,
			3, 7, 4,
			//Right face
			1, 5, 6,
			6, 2, 1,
			//Top face
			3, 2, 6,
			6, 7, 3,
			//Bottom face
			4, 5, 1,
			1, 0, 4
		};

		m_indexCount = sizeof(indices) / sizeof(unsigned int);	

		glGenVertexArrays(1, &m_vao);
		glGenBuffers(1, &m_vbo);
		glGenBuffers(1, &m_ebo);

		glBindVertexArray(m_vao);

		glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
		glBufferData(
			GL_ARRAY_BUFFER,
			sizeof(vertices),
			vertices,
			GL_STATIC_DRAW
		);

		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
		glBufferData(
			GL_ELEMENT_ARRAY_BUFFER,
			sizeof(indices),
			indices,
			GL_STATIC_DRAW
		);

		glVertexAttribPointer(
			0,
			3,
			GL_FLOAT,
			GL_FALSE,
			3 * sizeof(float),
			nullptr
		);

		glEnableVertexAttribArray(0);

		glBindVertexArray(0);
	}

	void Cube::Draw(const glm::mat4& model, const glm::mat4& view, const glm::mat4& projection)
	{
		/*glm::mat4 model = glm::mat4(1.0f);

		model = glm::translate(model, m_position);

		model = glm::rotate(
			model,
			glm::radians(m_rotation.x),
			glm::vec3(1.0f, 0.0f, 0.0f)
		);

		model = glm::rotate(
			model,
			glm::radians(m_rotation.y),
			glm::vec3(0.0f, 1.0f, 0.0f)
		);

		model = glm::rotate(
			model,
			glm::radians(m_rotation.z),
			glm::vec3(0.0f, 0.0f, 1.0f)
		);

		model = glm::scale(model, m_scale);*/

		DrawOutline(m_shader, model, view, projection);

		m_shader->Use();

		m_shader->SetMat4("model", model);
		m_shader->SetMat4("view", view);
		m_shader->SetMat4("projection", projection);

		m_shader->SetVec3("color", glm::vec3(0.2f, 0.7f, 1.0f));

		glBindVertexArray(m_vao);

		glDrawElements(
			GL_TRIANGLES,
			m_indexCount,
			GL_UNSIGNED_INT,
			nullptr
		);

		glBindVertexArray(0);
	}

} // namespace BigBox
