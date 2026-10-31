#include "Shaders/Shader.h"

#include <glm/gtc/type_ptr.hpp>

#include <fstream>
#include <sstream>
#include <iostream>

namespace BigBox
{

    Shader::Shader(const char* vertexPath, const char* fragmentPath)
    {
	    std::string vertexSource = ReadFile(vertexPath);  //read the vertex shader source code from the file
	    std::string fragmentSource = ReadFile(fragmentPath);  //read the fragment shader source code from the file

        GLuint vertexShader = CompileShader(
            GL_VERTEX_SHADER,
            vertexSource
        );

        GLuint fragmentShader = CompileShader(
            GL_FRAGMENT_SHADER,
            fragmentSource
        );

	    m_program = glCreateProgram();  //create a shader program

	    glAttachShader(m_program, vertexShader); //attach the vertex shader to the program
        glAttachShader(m_program, fragmentShader);

	    glLinkProgram(m_program); //conect the shaders into a program

        GLint success = 0;

        glGetProgramiv(
            m_program,
            GL_LINK_STATUS,
            &success
        );

        if (!success)
        {
            char infoLog[512];

            glGetProgramInfoLog(
                m_program,
                512,
                nullptr,
                infoLog
            );

            std::cerr
                << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n"
                << infoLog
                << std::endl;
        }

        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
    }

    Shader::~Shader()
    {
        if (m_program != 0)
            glDeleteProgram(m_program);
    }

    void Shader::Use() const
    {
        glUseProgram(m_program);
    }

    void Shader::SetMat4(
        const std::string& name,
        const glm::mat4& matrix
    ) const
    {
        GLint location = glGetUniformLocation(
            m_program,
            name.c_str()
        );

        glUniformMatrix4fv(
            location,
            1,
            GL_FALSE,
            glm::value_ptr(matrix)
        );
    }

    void Shader::SetVec3(
        const std::string& name,
        const glm::vec3& value
    ) const
    {
        GLint location = glGetUniformLocation(
            m_program,
            name.c_str()
        );

        glUniform3fv(
            location,
            1,
            glm::value_ptr(value)
        );
    }

    void Shader::SetInt(
        const std::string& name,
        int value
    ) const
    {
        GLint location = glGetUniformLocation(
            m_program,
            name.c_str()
        );

        glUniform1i(location, value);
    }

    GLuint Shader::CompileShader(
        GLenum type,
        const std::string& source
    )
    {
        GLuint shader = glCreateShader(type);

        const char* sourceCode = source.c_str();

        glShaderSource(
            shader,
            1,
            &sourceCode,
            nullptr
        );

        glCompileShader(shader);

        GLint success = 0;

        glGetShaderiv(
            shader,
            GL_COMPILE_STATUS,
            &success
        );

        if (!success)
        {
            char infoLog[512];

            glGetShaderInfoLog(
                shader,
                512,
                nullptr,
                infoLog
            );

            std::cerr
                << "ERROR::SHADER::COMPILATION_FAILED\n"
                << infoLog
                << std::endl;
        }

        return shader;
    }

    std::string Shader::ReadFile(const char* path)
    {
        std::ifstream file(path);

        if (!file.is_open())
        {
            std::cerr
                << "ERROR::SHADER::FILE_NOT_FOUND: "
                << path
                << std::endl;

            return "";
        }

        std::stringstream stream;

        stream << file.rdbuf();

        return stream.str();
    }

} // namespace BigBox
