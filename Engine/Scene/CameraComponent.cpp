#include "Scene/CameraComponent.h"

#include <glm/gtc/matrix_transform.hpp>

#include "Core/JsonUtils.h"
#include "Scene/ComponentType.h"
#include "Scene/GameObject.h"


namespace BigBox {
    glm::mat4 CameraComponent::GetViewMatrix(const GameObject& owner) const {
        glm::mat4 world = owner.GetWorldMatrix();
        // Remove the scale: a scaled camera would distort the image
        world[0] = glm::vec4(glm::normalize(glm::vec3(world[0])), 0.0f);
        world[1] = glm::vec4(glm::normalize(glm::vec3(world[1])), 0.0f);
        world[2] = glm::vec4(glm::normalize(glm::vec3(world[2])), 0.0f);
        return glm::inverse(world);
    }

    glm::mat4 CameraComponent::GetProjectionMatrix() const {
        return glm::perspective(glm::radians(fov), aspect, nearPlane, farPlane);
    }

    Frustum CameraComponent::GetFrustum(const GameObject& owner) const {
        return Frustum(GetProjectionMatrix() * GetViewMatrix(owner));
    }

    void CameraComponent::Save(nlohmann::json& j) const {
        j["Type"] = static_cast<int>(ComponentType::Camera);
        j["FOV"] = fov;
        j["Near"] = nearPlane;
        j["Far"] = farPlane;
    }

    void CameraComponent::Load(const nlohmann::json& j) {
        fov = JsonUtils::GetFloat(j, "FOV", fov);
        nearPlane = JsonUtils::GetFloat(j, "Near", nearPlane);
        farPlane = JsonUtils::GetFloat(j, "Far", farPlane);
    }
}