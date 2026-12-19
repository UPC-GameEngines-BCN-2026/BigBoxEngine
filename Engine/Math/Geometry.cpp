#include "Math/Geometry.h"

#include <algorithm>
#include <cfloat>
#include <cmath>

namespace BigBox
{
    glm::vec3 AABB::GetCorner(int i) const
    {
        return glm::vec3(
            (i & 1) ? maxPoint.x : minPoint.x,
            (i & 2) ? maxPoint.y : minPoint.y,
            (i & 4) ? maxPoint.z : minPoint.z);
    }

    bool AABB::Contains(const AABB& o) const
    {
        return glm::all(glm::lessThanEqual(minPoint, o.minPoint)) && glm::all(glm::greaterThanEqual(maxPoint, o.maxPoint));
    }

    void AABB::Enclose(const AABB& o)
    {
        minPoint = glm::min(minPoint, o.minPoint);
        maxPoint = glm::max(maxPoint, o.maxPoint);
    }

    AABB AABB::Transformed(const glm::mat4& matrix) const
    {
        AABB result(glm::vec3(FLT_MAX), glm::vec3(-FLT_MAX));
        for (int i = 0; i < 8; i++)
        {
            const glm::vec3 p = glm::vec3(matrix * glm::vec4(GetCorner(i), 1.0f));
            result.minPoint = glm::min(result.minPoint, p);
            result.maxPoint = glm::max(result.maxPoint, p);
        }
        return result;
    }

    Frustum::Frustum(const glm::mat4& vp) : m_inverseViewProjection(glm::inverse(vp))
    {
        // glm is column-major, so "row i" is built from column elements
        auto row = [&vp](int i) { return glm::vec4(vp[0][i], vp[1][i], vp[2][i], vp[3][i]); };

        const glm::vec4 planes[Count] = {
                row(3) + row(0), // left
                row(3) - row(0), // right
                row(3) + row(1), // bottom
                row(3) - row(1), // top
                row(3) + row(2), // near
                row(3) - row(2), // far
        };

        for (int i = 0; i < Count; i++)
        {
            const float length = glm::length(glm::vec3(planes[i]));
            m_planes[i].normal = glm::vec3(planes[i]) / length;
            m_planes[i].distance = planes[i].w / length;
        }
    }

    bool Frustum::Intersects(const AABB& box) const
    {
        for (int i = 0; i < Count; i++)
        {
            const Plane& plane = m_planes[i];
            // "positive vertex": the corner furthest along the plane normal.
            // if all are behind the plane, the whole box is outside.
            const glm::vec3 positive(
                plane.normal.x >= 0.0f ? box.maxPoint.x : box.minPoint.x,
                plane.normal.y >= 0.0f ? box.maxPoint.y : box.minPoint.y,
                plane.normal.z >= 0.0f ? box.maxPoint.z : box.minPoint.z);

            if (plane.SignedDistance(positive) < 0.0f)
                return false;
        }
        return true;
    }

    void Frustum::GetCorners(glm::vec3 out[8]) const
    {
        for (int i = 0; i < 8; i++)
        {
            const glm::vec4 ndc((i & 1) ? 1.0f : -1.0f, (i & 2) ? 1.0f : -1.0f, (i & 4) ? 1.0f : -1.0f, 1.0f);
            const glm::vec4 world = m_inverseViewProjection * ndc;
            out[i] = glm::vec3(world) / world.w;
        }
    }

    bool RayIntersectsAABB(const glm::vec3& origin, const glm::vec3& direction, const AABB& box, float& outDistance)
    {
        float tMin = 0.0f;
        float tMax = FLT_MAX;
        for (int i = 0; i < 3; ++i)
        {
            if (std::abs(direction[i]) < 1e-8f)
            {
                if (origin[i] < box.minPoint[i] || origin[i] > box.maxPoint[i])
                    return false;
                continue;
            }
            float t1 = (box.minPoint[i] - origin[i]) / direction[i];
            float t2 = (box.maxPoint[i] - origin[i]) / direction[i];
            if (t1 > t2) std::swap(t1, t2);
            tMin = std::max(tMin, t1);
            tMax = std::min(tMax, t2);
            if (tMin > tMax)
                return false;
        }
        outDistance = tMin;
        return true;
    }
}