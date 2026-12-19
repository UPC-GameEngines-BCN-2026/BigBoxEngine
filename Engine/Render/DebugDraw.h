#pragma once

#include <vector>
#include <glm/glm.hpp>

namespace BigBox {
    class Shader;
    class Frustum;
    struct AABB;

 
    class DebugDraw {
    
    public:
        DebugDraw();
        ~DebugDraw();
        DebugDraw(const DebugDraw&) = delete;
        DebugDraw& operator=(const DebugDraw&) = delete;

        void AddLine(const glm::vec3& a, const glm::vec3& b, const glm::vec3& color);
        void AddBox(const glm::vec3 corners[8], const glm::vec3& color); // corners in AABB::GetCorner order
        void AddAABB(const AABB& box, const glm::vec3& color);
        void AddFrustum(const Frustum& frustum, const glm::vec3& color);

        void Flush(const Shader& shader, const glm::mat4& view, const glm::mat4& projection);

    private:
        struct Batch {
            glm::vec3 color;
            std::vector<glm::vec3> points;
        };
        std::vector<Batch> m_batches; // one per color, because the shader takes a single color uniform

        unsigned int m_vao = 0;
        unsigned int m_vbo = 0;
    };
}