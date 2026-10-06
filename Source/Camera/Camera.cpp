#include "Camera/Camera.h"

#include <glm/gtc/matrix_transform.hpp>

Camera::Camera(float width, float height)
  : m_position(4.0f, 3.0f, 5.0f),
    m_target(0.0f, 0.0f, 0.0f),
    m_width(width),
    m_height(height),
    m_fov(45.0f),
    m_nearPlane(0.1f),
    m_farPlane(100.0f)
{
}

glm::mat4 Camera::GetViewMatrix() const  // Returns the view matrix for the camera
{
    return glm::lookAt(
        m_position,
        m_target,
        glm::vec3(0.0f, 1.0f, 0.0f)
    );
}

glm::mat4 Camera::GetProjectionMatrix() const  // Returns the projection matrix for the camera
{
    float aspectRatio = m_width / m_height;

    return glm::perspective(
        glm::radians(m_fov),
        aspectRatio,
        m_nearPlane,
        m_farPlane
    );
}

void Camera::SetPosition(const glm::vec3& position)
{
    m_position = position;
}

void Camera::SetSize(float width, float height)
{
    m_width = width;
    m_height = height;
}