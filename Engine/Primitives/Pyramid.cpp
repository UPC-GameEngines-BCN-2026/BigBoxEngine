#include "Primitives/Pyramid.h"
#include <glm/gtc/matrix_transform.hpp>
#include <vector>

namespace BigBox
{

    Pyramid::Pyramid()
    {
        CreateMesh();
        m_shader = new Shader(VERTEX_SHADER_PATH, FRAGMENT_SHADER_PATH);
    }

    Pyramid::~Pyramid()
    {
        delete m_shader;
        m_shader = nullptr;
    }

    void Pyramid::CreateMesh()
    {
	    // Five vertices: four for the base and one for the apex
        std::vector<float> vertices = {
            -0.5f, -0.5f, -0.5f,
             0.5f, -0.5f, -0.5f,
             0.5f, -0.5f,  0.5f,
            -0.5f, -0.5f,  0.5f,
             0.0f,  0.5f,  0.0f
        };

	    // Two triangles for the base and four triangles for the sides
        std::vector<unsigned int> indices = {
            0, 2, 1,  0, 3, 2,
            0, 1, 4,
            1, 2, 4,
            2, 3, 4,
            3, 0, 4
        };

	    m_indexCount = static_cast<GLsizei>(indices.size()); // Store the number of indices for rendering

	    // Generate and bind the VAO, VBO, and EBO
        glGenVertexArrays(1, &m_vao);
        glGenBuffers(1, &m_vbo);
        glGenBuffers(1, &m_ebo);

        glBindVertexArray(m_vao);

        glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float),
            vertices.data(), GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int),
            indices.data(), GL_STATIC_DRAW);

        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
        glEnableVertexAttribArray(0);

        glBindVertexArray(0);
    }

    void Pyramid::Draw(const glm::mat4& model, const glm::mat4& view, const glm::mat4& projection)
    {
	    /*
        // Create the model matrix for the pyramid
        glm::mat4 model(1.0f);
        model = glm::translate(model, m_position);
        model = glm::rotate(model, glm::radians(m_rotation.x), glm::vec3(1, 0, 0));
        model = glm::rotate(model, glm::radians(m_rotation.y), glm::vec3(0, 1, 0));
        model = glm::rotate(model, glm::radians(m_rotation.z), glm::vec3(0, 0, 1));
        model = glm::scale(model, m_scale);
        */
        DrawOutline(m_shader, model, view, projection);

	    // Use the shader and set the uniform variables
        m_shader->Use();
        m_shader->SetMat4("model", model);
        m_shader->SetMat4("view", view);
        m_shader->SetMat4("projection", projection);
        m_shader->SetVec3("color", glm::vec3(0.9f, 0.6f, 0.2f));

	    // Bind the VAO and draw the pyramid
        glBindVertexArray(m_vao);
        glDrawElements(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, nullptr);
        glBindVertexArray(0);
    }

} // namespace BigBox
