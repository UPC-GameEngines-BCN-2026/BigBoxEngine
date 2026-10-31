#pragma once

#include <string>
#include <vector>

#include <glm/glm.hpp>

namespace BigBox
{

	struct Vertex
	{
		glm::vec3 position{ 0.0f };
		glm::vec3 normal{ 0.0f, 1.0f, 0.0f };
		glm::vec2 texCoord{ 0.0f };
		glm::vec4 color{ 1.0f, 1.0f, 1.0f, 1.0f };
	};

	class Mesh
	{
	public:
		Mesh(std::string name, const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices,
			 bool hasNormals, bool hasTexCoords, bool hasColors);
		~Mesh();

		Mesh(const Mesh&) = delete;
		Mesh& operator=(const Mesh&) = delete;

		void Draw() const;
		void DrawVertexNormals() const;
		void DrawFaceNormals() const;
		void DrawVertexNormalPoints() const;
		void DrawFaceNormalPoints() const;

		const std::string& GetName() const { return m_name; }
		int GetVertexCount() const { return m_vertexCount; }
		int GetIndexCount() const { return m_indexCount; }
		int GetTriangleCount() const { return m_indexCount / 3; }

		bool HasNormals() const { return m_hasNormals; }
		bool HasTexCoords() const { return m_hasTexCoords; }
		bool HasColors() const { return m_hasColors; }

		const glm::vec3& GetAabbMin() const { return m_aabbMin; }
		const glm::vec3& GetAabbMax() const { return m_aabbMax; }

	private:
		struct LineBuffer
		{
			unsigned int lineVao = 0;
			unsigned int pointVao = 0;
			unsigned int vbo = 0;
			int vertexCount = 0;
		};

		static LineBuffer CreateLineBuffer(const std::vector<glm::vec3>& points);
		static void DestroyLineBuffer(LineBuffer& buffer);
		static void DrawLineBuffer(const LineBuffer& buffer);
		static void DrawPointBuffer(const LineBuffer& buffer);

		void BuildNormalLines(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices);

		std::string m_name;

		unsigned int m_vao = 0;
		unsigned int m_vbo = 0;
		unsigned int m_ebo = 0;
		int m_vertexCount = 0;
		int m_indexCount = 0;

		LineBuffer m_vertexNormals;
		LineBuffer m_faceNormals;

		bool m_hasNormals = false;
		bool m_hasTexCoords = false;
		bool m_hasColors = false;

		glm::vec3 m_aabbMin{ 0.0f };
		glm::vec3 m_aabbMax{ 0.0f };
	};

}
