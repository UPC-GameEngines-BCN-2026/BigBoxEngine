#pragma once

#include <glm/glm.hpp>

class Camera
{
public:
    Camera(float width, float height);

    glm::mat4 GetViewMatrix() const;
    glm::mat4 GetProjectionMatrix() const;

    void SetPosition(const glm::vec3& position);
	void SetSize(float width, float height);

private:
    glm::vec3 m_position;
    glm::vec3 m_target;

    float m_width;
    float m_height;

    float m_fov;
    float m_nearPlane;
    float m_farPlane;
};