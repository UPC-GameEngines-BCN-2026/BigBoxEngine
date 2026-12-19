#pragma once	

#include <memory>

#include <glad/glad.h>
#include <glm/glm.hpp>

#include "Primitives/PrimitivesType.h"

namespace BigBox
{

	class Shader;

	class Primitive
	{
	public:
		const glm::vec3& GetAabbMin() const { return m_aabbMin; }
		const glm::vec3& GetAabbMax() const { return m_aabbMax; }

		virtual ~Primitive();

		virtual void Draw(const glm::mat4& model, const glm::mat4& view, const glm::mat4& projection) = 0;

		/*void SetPosition(const glm::vec3& position);
		void SetRotation(const glm::vec3& rotation);
		void SetScale(const glm::vec3& scale);	*/

	protected:

		glm::vec3 m_aabbMin{ -0.5f };
		glm::vec3 m_aabbMax{ 0.5f };

		// Relative to the working directory (project root)
		static constexpr const char* VERTEX_SHADER_PATH   = "Assets/Shaders/basic.vert";
		static constexpr const char* FRAGMENT_SHADER_PATH = "Assets/Shaders/basic.frag";

		Primitive();

		void DrawOutline(Shader* shader,
						 const glm::mat4& model,
						 const glm::mat4& view,
						 const glm::mat4& projection);

		glm::vec3 m_position{0.0f, 0.0f, 0.0f};
		glm::vec3 m_rotation{0.0f, 0.0f, 0.0f};
		glm::vec3 m_scale{1.0f, 1.0f, 1.0f};

		GLuint m_vao = 0;
		GLuint m_vbo = 0;
		GLuint m_ebo = 0;
		GLsizei m_indexCount = 0;
	};

	std::unique_ptr<Primitive> CreatePrimitive(PrimitiveType type);

} // namespace BigBox
