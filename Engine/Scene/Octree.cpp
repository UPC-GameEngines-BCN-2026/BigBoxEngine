#include "Scene/Octree.h"

#include <algorithm>

#include "Render/DebugDraw.h"
#include "Scene/GameObject.h"

namespace BigBox
{
    void Octree::Build(const std::vector<std::unique_ptr<GameObject>>& gameObjects)
    {
        m_root.reset();

        std::vector<Entry> entries;
        AABB bounds;
        for (const std::unique_ptr<GameObject>& gameObject : gameObjects)
        {
            Entry entry{ gameObject.get(), AABB() };
            if (!gameObject->GetWorldAABB(entry.box))
                continue; // empty GameObjects / cameras: nothing to draw

            if (entries.empty())
                bounds = entry.box;
            else
                bounds.Enclose(entry.box);
            entries.push_back(entry);
        }
        if (entries.empty())
            return;

        // Make the root a cube so every child is a cube too
        const glm::vec3 center = bounds.GetCenter();
        const glm::vec3 size = bounds.GetSize();
        const float half = std::max(size.x, std::max(size.y, size.z)) * 0.5f + 0.01f;

        m_root = std::make_unique<Node>();
        m_root->box = AABB(center - glm::vec3(half), center + glm::vec3(half));
        for (const Entry& entry : entries)
            Insert(*m_root, entry, 0);
    }

    void Octree::Insert(Node& node, const Entry& entry, int depth)
    {
        if (!node.IsLeaf())
        {
            for (std::unique_ptr<Node>& child : node.children)
            {
                if (child->box.Contains(entry.box))
                {
                    Insert(*child, entry, depth + 1);
                    return;
                }
            }
            node.entries.push_back(entry); // overlaps several children: stays in this node
            return;
        }

        node.entries.push_back(entry);
        if (static_cast<int>(node.entries.size()) > MAX_OBJECTS && depth < MAX_DEPTH)
            Split(node, depth);
    }

    void Octree::Split(Node& node, int depth)
    {
        const glm::vec3 center = node.box.GetCenter();
        for (int i = 0; i < 8; i++)
        {
            const glm::vec3 corner = node.box.GetCorner(i);
            node.children[i] = std::make_unique<Node>();
            node.children[i]->box = AABB(glm::min(center, corner), glm::max(center, corner));
        }

        std::vector<Entry> entries;
        entries.swap(node.entries);
        for (const Entry& entry : entries)
            Insert(node, entry, depth); // node is no longer a leaf: goes down to a child or stays here
    }

    void Octree::CollectIntersecting(const Frustum& frustum, std::vector<GameObject*>& out) const
    {
        if (m_root != nullptr)
            Collect(*m_root, frustum, out);
    }

    void Octree::Collect(const Node& node, const Frustum& frustum, std::vector<GameObject*>& out) const
    {
        if (!frustum.Intersects(node.box))
            return; // the whole branch is discarded with a single test

        for (const Entry& entry : node.entries)
            if (frustum.Intersects(entry.box))
                out.push_back(entry.gameObject);

        if (!node.IsLeaf())
            for (const std::unique_ptr<Node>& child : node.children)
                Collect(*child, frustum, out);
    }

    void Octree::CollectIntersecting(const glm::vec3& origin, const glm::vec3& direction, std::vector<GameObject*>& out) const
    {
        if (m_root != nullptr)
            Collect(*m_root, origin, direction, out);
    }

    void Octree::Collect(const Node& node, const glm::vec3& origin, const glm::vec3& direction, std::vector<GameObject*>& out) const
    {
        float distance;
        if (!RayIntersectsAABB(origin, direction, node.box, distance))
            return;

        for (const Entry& entry : node.entries)
            if (RayIntersectsAABB(origin, direction, entry.box, distance))
                out.push_back(entry.gameObject);

        if (!node.IsLeaf())
            for (const std::unique_ptr<Node>& child : node.children)
                Collect(*child, origin, direction, out);
    }

    void Octree::AddDebugLines(DebugDraw& debugDraw, const glm::vec3& color) const
    {
        if (m_root != nullptr)
            AddDebugLines(*m_root, debugDraw, color);
    }

    void Octree::AddDebugLines(const Node& node, DebugDraw& debugDraw, const glm::vec3& color) const
    {
        debugDraw.AddAABB(node.box, color);
        if (!node.IsLeaf())
            for (const std::unique_ptr<Node>& child : node.children)
                AddDebugLines(*child, debugDraw, color);
    }
}