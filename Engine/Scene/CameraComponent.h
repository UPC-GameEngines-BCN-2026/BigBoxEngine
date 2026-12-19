#pragma once

#include <glm/glm.hpp>
#include <nlohmann/json_fwd.hpp>

#include "Math/Geometry.h"

namespace BigBox {
    class GameObject;

    // Camera attached to a GameObject. It looks down the owner's local -Z axis, so you move and rotate it with the GameObject's Transform (Inspector or gizmo).
    struct CameraComponent
    {
        float fov = 60.0f;            // vertical, in degrees
        float nearPlane = 0.1f;
        float farPlane = 30.0f;
        float aspect = 16.0f / 9.0f;  // updated by the Game window every frame

        glm::mat4 GetViewMatrix(const GameObject& owner) const;
        glm::mat4 GetProjectionMatrix() const;
        Frustum GetFrustum(const GameObject& owner) const;

        void Save(nlohmann::json& j) const;
        void Load(const nlohmann::json& j);
    };
}