#pragma once

#include <memory>
#include <vector>

#include "Math/Geometry.h"

namespace BigBox
{
    class GameObject;
    class DebugDraw;

    // Spatial partition of the scene's world AABBs. Rebuilt every frame, so moving objects are always right.
    class Octree
    {
    public:
        void Build(const std::vector<std::unique_ptr<GameObject>>& gameObjects);
        void Clear() { m_root.reset(); }
        bool IsEmpty() const { return m_root == nullptr; }

        void CollectIntersecting(const Frustum& frustum, std::vector<GameObject*>& out) const;
        void CollectIntersecting(const glm::vec3& origin, const glm::vec3& direction, std::vector<GameObject*>& out) const;
        void AddDebugLines(DebugDraw& debugDraw, const glm::vec3& color) const;

    private:
        static constexpr int MAX_OBJECTS = 4; // per node before splitting
        static constexpr int MAX_DEPTH = 6;

        struct Entry
        {
            GameObject* gameObject;
            AABB box;
        };

        struct Node
        {
            AABB box;
            std::vector<Entry> entries;
            std::unique_ptr<Node> children[8];
            bool IsLeaf() const { return children[0] == nullptr; }
        };

        void Insert(Node& node, const Entry& entry, int depth);
        void Split(Node& node, int depth);
        void Collect(const Node& node, const Frustum& frustum, std::vector<GameObject*>& out) const;
        void Collect(const Node& node, const glm::vec3& origin, const glm::vec3& direction, std::vector<GameObject*>& out) const;
        void AddDebugLines(const Node& node, DebugDraw& debugDraw, const glm::vec3& color) const;

        std::unique_ptr<Node> m_root;
    };
}