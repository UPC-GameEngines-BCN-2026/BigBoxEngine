#pragma once
#include <glm/glm.hpp>

namespace BigBox
{
	struct AABB {
        glm::vec3 minPoint{ 0.0f };
        glm::vec3 maxPoint{ 0.0f };

        AABB() = default;
        AABB(const glm::vec3& minP, const glm::vec3& maxP) : minPoint(minP), maxPoint(maxP) {}

        glm::vec3 GetCenter() const { return (minPoint + maxPoint) * 0.5f; }
        glm::vec3 GetSize() const { return maxPoint - minPoint; }

        // Corner i: bit 0 -> x, bit 1 -> y, bit 2 -> z (0 = min, 1 = max)
        glm::vec3 GetCorner(int i) const;

        bool Contains(const AABB& other) const;
        void Enclose(const AABB& other);

        // Box (in world space) that contains this box after transforming it by matrix
        AABB Transformed(const glm::mat4& matrix) const;
	};

    struct Plane {
        glm::vec3 normal{ 0.0f, 1.0f, 0.0f }; // points to the inside of the frustum
        float distance = 0.0f;
        float SignedDistance(const glm::vec3& point) const { return glm::dot(normal, point) + distance; }
    };

    class Frustum
    {
    public:
        Frustum() = default;
        explicit Frustum(const glm::mat4& viewProjection);

        bool Intersects(const AABB& box) const;
        // Same bit order as AABB::GetCorner, bit 2 = 0 near plane, 1 far plane
        void GetCorners(glm::vec3 out[8]) const;

    private:
        enum { Left, Right, Bottom, Top, Near, Far, Count };
        Plane m_planes[Count];
        glm::mat4 m_inverseViewProjection{ 1.0f };
    };

    bool RayIntersectsAABB(const glm::vec3& origin, const glm::vec3& direction, const AABB& box, float& outDistance);

}