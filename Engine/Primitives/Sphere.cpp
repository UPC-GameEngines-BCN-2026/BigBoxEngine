#include "Primitives/Sphere.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>

#include <vector>
#include <cmath>

namespace BigBox
{

    Sphere::Sphere()
    {
        CreateMesh();

        m_shader = new Shader(
            VERTEX_SHADER_PATH,
            FRAGMENT_SHADER_PATH
        );

        m_aabbMin = glm::vec3(-1.0f);
		m_aabbMax = glm::vec3(1.0f);
    }

    Sphere::~Sphere()
    {
        delete m_shader;
        m_shader = nullptr;
    }

    void Sphere::CreateMesh()
    {
        std::vector<float> vertices;
        std::vector<unsigned int> indices;

        const float radius = 1.0f;

        // Vertices
        for (int ring = 0; ring <= m_rings; ++ring)
        {
            float phi =
                glm::pi<float>() *
                static_cast<float>(ring) /
                static_cast<float>(m_rings);

            for (int segment = 0; segment <= m_segments; ++segment)
            {
                float theta =
                    2.0f * glm::pi<float>() *
                    static_cast<float>(segment) /
                    static_cast<float>(m_segments);

                float x =
                    radius *
                    std::sin(phi) *
                    std::cos(theta);

                float y =
                    radius *
                    std::cos(phi);

                float z =
                    radius *
                    std::sin(phi) *
                    std::sin(theta);

                vertices.push_back(x);
                vertices.push_back(y);
                vertices.push_back(z);
            }
        }

        // Indices
        for (int ring = 0; ring < m_rings; ++ring)
        {
            for (int segment = 0; segment < m_segments; ++segment)
            {
                unsigned int current =
                    ring * (m_segments + 1) + segment;

                unsigned int next =
                    current + m_segments + 1;

                indices.push_back(current);
                indices.push_back(next);
                indices.push_back(current + 1);

                indices.push_back(current + 1);
                indices.push_back(next);
                indices.push_back(next + 1);
            }
        }

        m_indexCount =
            static_cast<GLsizei>(indices.size());

        // vao
        glGenVertexArrays(1, &m_vao);

        // vbo
        glGenBuffers(1, &m_vbo);

        // ebo
        glGenBuffers(1, &m_ebo);

        glBindVertexArray(m_vao);

        glBindBuffer(GL_ARRAY_BUFFER, m_vbo);

        glBufferData(
            GL_ARRAY_BUFFER,
            vertices.size() * sizeof(float),
            vertices.data(),
            GL_STATIC_DRAW
        );

        glBindBuffer(
            GL_ELEMENT_ARRAY_BUFFER,
            m_ebo
        );

        glBufferData(
            GL_ELEMENT_ARRAY_BUFFER,
            indices.size() * sizeof(unsigned int),
            indices.data(),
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

    void Sphere::Draw(const glm::mat4& model, const glm::mat4& view, const glm::mat4& projection)
    {
        /*glm::mat4 model = glm::mat4(1.0f);

        model = glm::translate(
            model,
            m_position
        );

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

        model = glm::scale(
            model,
            m_scale
        );*/

        DrawOutline(m_shader, model, view, projection);

        m_shader->Use();

        m_shader->SetMat4(
            "model",
            model
        );

        m_shader->SetMat4(
            "view",
            view
        );

        m_shader->SetMat4(
            "projection",
            projection
        );

        m_shader->SetVec3(
            "color",
            glm::vec3(1.0f, 0.0f, 0.0f)
        );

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
