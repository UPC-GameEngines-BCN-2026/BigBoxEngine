#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>

#include <string>

namespace BigBox
{

	class Shader
	{
	public:
		Shader(const char* vertexPath, const char* fragmentPath);
		~Shader();

		void Use() const;

		void SetMat4(const std::string& name, const glm::mat4& matrix) const;	
		void SetVec3(const std::string& name, const glm::vec3& value) const;
		void SetInt(const std::string& name, int value) const;

	private:
		GLuint CompileShader(GLenum type, const std::string& source);
		std::string ReadFile(const char* path);

	private:
		GLuint m_program = 0;
	};

} // namespace BigBox
