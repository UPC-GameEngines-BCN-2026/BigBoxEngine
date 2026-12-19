#include "Render/DebugDraw.h"
#include <glad/glad.h>
#include "Math/Geometry.h"
#include "Shaders/Shader.h"

namespace BigBox {
	DebugDraw::DebugDraw() {
		glGenVertexArrays(1, &m_vao);
		glGenBuffers(1, &m_vbo);
		glBindVertexArray(m_vao);
		glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
		glEnableVertexAttribArray(0);
		glBindVertexArray(0);
	}

	DebugDraw::~DebugDraw() {
		glDeleteVertexArrays(1, &m_vao);
		glDeleteBuffers(1, &m_vbo);
	}

	void DebugDraw::AddLine(const glm::vec3& a, const glm::vec3& b, const glm::vec3& color) {
		Batch* batch = nullptr;
		for (Batch& existing : m_batches)
			if (existing.color == color)
				batch = &existing;

		if (batch == nullptr) {
			m_batches.push_back({ color, {} });
			batch = &m_batches.back();
		}
		batch->points.push_back(a);
		batch->points.push_back(b);
	}

	void DebugDraw::AddBox(const glm::vec3 corners[8], const glm::vec3& color) {
		// The 12 edges join corners whose index differs in exactly one bit
		for (int i = 0; i < 8; i++)
			for (int bit = 1; bit <= 4; bit <<= 1)
				if ((i & bit) == 0)
					AddLine(corners[i], corners[i | bit], color);
	}

	void DebugDraw::AddAABB(const AABB& box, const glm::vec3& color) {
		glm::vec3 corners[8];
		for (int i = 0; i < 8; i++)
			corners[i] = box.GetCorner(i);
		AddBox(corners, color);
	}

	void DebugDraw::AddFrustum(const Frustum& frustum, const glm::vec3& color) {
		glm::vec3 corners[8];
		frustum.GetCorners(corners);
		AddBox(corners, color);
	}

	void DebugDraw::Flush(const Shader& shader, const glm::mat4& view, const glm::mat4& projection) {
		shader.Use();
		shader.SetMat4("model", glm::mat4(1.0f)); // points are already in world space
		shader.SetMat4("view", view);
		shader.SetMat4("projection", projection);

		glBindVertexArray(m_vao);
		glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
		for (const Batch& batch : m_batches)
		{
			if (batch.points.empty())
				continue;
			shader.SetVec3("color", batch.color);
			glBufferData(GL_ARRAY_BUFFER, batch.points.size() * sizeof(glm::vec3), batch.points.data(), GL_STREAM_DRAW);
			glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(batch.points.size()));
		}
		glBindVertexArray(0);

		m_batches.clear();
	}


}



