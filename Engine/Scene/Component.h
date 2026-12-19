#pragma once
#include <nlohmann/json_fwd.hpp>
#include "Scene/ComponentType.h"

namespace BigBox
{
    class GameObject;

    class Component
    {
    public:
        Component(GameObject& owner, ComponentType type) : m_owner(owner), m_type(type) {}
        virtual ~Component() = default;

        ComponentType GetType() const { return m_type; }
        GameObject& GetOwner() const { return m_owner; }

        virtual void Save(nlohmann::json& j) const = 0;
        virtual void Load(const nlohmann::json& j) = 0;

    protected:
        GameObject& m_owner;
        ComponentType m_type;
    };
}