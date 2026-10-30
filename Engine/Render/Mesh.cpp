#include "Render/Mesh.h"

#include <cstddef>
#include <iostream>
#include <utility>

#include <glad/glad.h>

namespace BigBox
{

	Mesh::Mesh(std::string name, const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices,
			   bool hasNormals, bool hasTexCoords, bool hasColors)
		: m_name(std::move(name)),
		  m_vertexCount(static_cast<int>(vertices.size())),
		  m_indexCount(static_cast<int>(indices.size())),
		  m_hasNormals(hasNormals),
		  m_hasTexCoords(hasTexCoords),
		  m_hasColors(hasColors)
	{
		if (!vertices.empty())
		{
			m_aabbMin = vertices[0].position;
			m_aabbMax = vertices[0].position;
			for (const Vertex& vertex : vertices)
			{
				m_aabbMin = glm::min(m_aabbMin, vertex.position);
				m_aabbMax = glm::max(m_aabbMax, vertex.position);
			}
		}

		glGenVertexArrays(1, &m_vao);
		glGenBuffers(1, &m_vbo);
		glGenBuffers(1, &m_ebo);

		glBindVertexArray(m_vao);

		glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
		glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

		const GLsizei stride = sizeof(Vertex);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(offsetof(Vertex, position)));
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(offsetof(Vertex, normal)));
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(offsetof(Vertex, texCoord)));
		glEnableVertexAttribArray(2);
		glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(offsetof(Vertex, color)));
		glEnableVertexAttribArray(3);

		glBindVertexArray(0);

		BuildNormalLines(vertices, indices);
	}

	Mesh::~Mesh()
	{
		DestroyLineBuffer(m_vertexNormals);
		DestroyLineBuffer(m_faceNormals);

		if (m_ebo != 0)
			glDeleteBuffers(1, &m_ebo);
		if (m_vbo != 0)
			glDeleteBuffers(1, &m_vbo);
		if (m_vao != 0)
			glDeleteVertexArrays(1, &m_vao);
	}

	void Mesh::Draw() const
	{
		glBindVertexArray(m_vao);
		glDrawElements(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, nullptr);
		glBindVertexArray(0);
	}

	void Mesh::DrawVertexNormals() const
	{
		DrawLineBuffer(m_vertexNormals);
	}

	void Mesh::DrawFaceNormals() const
	{
		DrawLineBuffer(m_faceNormals);
	}

	void Mesh::DrawVertexNormalPoints() const
	{
		DrawPointBuffer(m_vertexNormals);
	}

	void Mesh::DrawFaceNormalPoints() const
	{
		DrawPointBuffer(m_faceNormals);
	}

	void Mesh::BuildNormalLines(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices)
	{
		const float length = glm::length(m_aabbMax - m_aabbMin) * 0.05f;

		std::vector<glm::vec3> vertexLines;
		vertexLines.reserve(vertices.size() * 2);
		for (int i = 0; i < vertices.size(); i++)
		{
			vertexLines.push_back(vertices[i].position);
			vertexLines.push_back(vertices[i].position + vertices[i].normal * length);
		}

		std::vector<glm::vec3> faceLines;
		faceLines.reserve((indices.size() / 3) * 2);
		for (size_t i = 0; i + 2 < indices.size(); i += 3)
		{
			const glm::vec3& a = vertices[indices[i]].position;
			const glm::vec3& b = vertices[indices[i + 1]].position;
			const glm::vec3& c = vertices[indices[i + 2]].position;

			const glm::vec3 cross = glm::cross(b - a, c - a);
			if (glm::length(cross) <= 0.0f)
				continue;

			const glm::vec3 center = (a + b + c) / 3.0f;
			faceLines.push_back(center);
			faceLines.push_back(center + glm::normalize(cross) * length);
		}

		m_vertexNormals = CreateLineBuffer(vertexLines);
		m_faceNormals = CreateLineBuffer(faceLines);
	}

	Mesh::LineBuffer Mesh::CreateLineBuffer(const std::vector<glm::vec3>& points)
	{
		LineBuffer buffer;
		buffer.vertexCount = static_cast<int>(points.size());

		glGenBuffers(1, &buffer.vbo);
		glBindBuffer(GL_ARRAY_BUFFER, buffer.vbo);
		glBufferData(GL_ARRAY_BUFFER, points.size() * sizeof(glm::vec3), points.data(), GL_STATIC_DRAW);

		glGenVertexArrays(1, &buffer.lineVao);
		glBindVertexArray(buffer.lineVao);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);
		glEnableVertexAttribArray(0);

		glGenVertexArrays(1, &buffer.pointVao);
		glBindVertexArray(buffer.pointVao);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 2 * sizeof(glm::vec3), nullptr);
		glEnableVertexAttribArray(0);

		glBindVertexArray(0);

		return buffer;
	}

	void Mesh::DestroyLineBuffer(LineBuffer& buffer)
	{
		if (buffer.vbo != 0)
			glDeleteBuffers(1, &buffer.vbo);
		if (buffer.lineVao != 0)
			glDeleteVertexArrays(1, &buffer.lineVao);
		if (buffer.pointVao != 0)
			glDeleteVertexArrays(1, &buffer.pointVao);
		buffer = LineBuffer{};
	}

	void Mesh::DrawLineBuffer(const LineBuffer& buffer)
	{
		glBindVertexArray(buffer.lineVao);
		glDrawArrays(GL_LINES, 0, buffer.vertexCount);
		glBindVertexArray(0);
	}

	void Mesh::DrawPointBuffer(const LineBuffer& buffer)
	{
		glBindVertexArray(buffer.pointVao);
		glDrawArrays(GL_POINTS, 0, buffer.vertexCount / 2);
		glBindVertexArray(0);
	}

}
