#include "Camera/Camera.h"

#include "Core/JsonUtils.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>
#include <cmath>

namespace BigBox
{

    Camera::Camera(float width, float height)
      : m_position(4.0f, 3.0f, 5.0f),
        m_target(0.0f, 0.0f, 0.0f),
        m_width(width),
        m_height(height),
        m_fov(45.0f),
        m_nearPlane(0.1f),
        m_farPlane(1000.0f)
    {

	    glm::vec3 direction = glm::normalize(m_target - m_position);

	    m_yaw = glm::degrees(atan2(direction.z, direction.x));
	    m_pitch = glm::degrees(asin(direction.y));
    }

    // Helper function to calculate the direction vector from yaw and pitch angles
    static glm::vec3 CalculateDirection(float yaw, float pitch)
    {
        glm::vec3 direction;

        direction.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
        direction.y = sin(glm::radians(pitch));
        direction.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    
        return glm::normalize(direction);
    }

    glm::mat4 Camera::GetViewMatrix() const  // Returns the view matrix for the camera
    {
	    //glm::vec3 direction = CalculateDirection(m_yaw, m_pitch);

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

    void Camera::Rotate(float deltaX, float deltaY)
    {
     const float sensitivity = 0.1f; // Adjust this value to control rotation speed
    
        m_yaw += deltaX * sensitivity;
        m_pitch += deltaY * sensitivity;

        // Clamp the pitch angle to prevent flipping
	    m_pitch = glm::clamp(m_pitch, -89.0f, 89.0f);

        // Update the target position based on the new yaw and pitch
        glm::vec3 direction;
	    direction.x = cos(glm::radians(m_yaw)) * cos(glm::radians(m_pitch));
        direction.y = sin(glm::radians(m_pitch));
        direction.z = sin(glm::radians(m_yaw)) * cos(glm::radians(m_pitch));

	    m_target = m_position + glm::normalize(direction);
    }

    ///////////
	//Movement same direction as the camera is facing
    ///////////


    //void Camera::MoveForward(float distance)
    //{
    //    glm::vec3 direction = CalculateDirection(m_yaw, m_pitch);

    //    m_position += direction * distance;
	   // m_target = m_position + direction; // Update the target position based on the new camera position
    //}

    //void Camera::MoveSides(float distance)
    //{
    //    glm::vec3 direction = CalculateDirection(m_yaw, m_pitch);

	   // // Calculate the right vector using the cross product of the direction and the up vector
	   // glm::vec3 right = glm::normalize(\
    //        glm::cross(direction, glm::vec3(0.0f, 1.0f, 0.0f))
    //    );

	   // m_position += right * distance;
	   // m_target = m_position + direction; // Update the target position based on the new camera position
    //}


    ////////////
	//Movement parallel to the ground, ignoring the camera's pitch
    ////////////

    void Camera::MoveForward(float distance)
    {
        // Get the camera's forward direction
        glm::vec3 direction = CalculateDirection(m_yaw, m_pitch);

        // Keep movement parallel to the ground
        direction.y = 0.0f;
        direction = glm::normalize(direction);

        m_position += direction * distance;

        // Keep the camera looking in its current direction
        m_target = m_position + CalculateDirection(m_yaw, m_pitch);
    }

    void Camera::MoveSides(float distance)
    {
        glm::vec3 direction = CalculateDirection(m_yaw, m_pitch);

        
        direction.y = 0.0f;
        direction = glm::normalize(direction);

        // Calculate the horizontal right direction
        glm::vec3 right = glm::normalize(
            glm::cross(direction, glm::vec3(0.0f, 1.0f, 0.0f))
        );

        m_position += right * distance;

        m_target = m_position + CalculateDirection(m_yaw, m_pitch);
    }

    void Camera::MoveVertical(float distance)
    {
        m_position.y += distance;
        m_target = m_position + CalculateDirection(m_yaw, m_pitch); 
    }

    void Camera::Zoom(float amount)
    {

		glm::vec3 direction = CalculateDirection(m_yaw, m_pitch);

		// Move the camera forward or backward along its viewing direction
        m_position += direction * amount;

        // Update the target position based on the new camera position
		m_target = m_position + direction;
    }

    void Camera::FocusAt(const glm::vec3& target)
    {
		glm::vec3 direction = CalculateDirection(m_yaw, m_pitch);
		m_target = target; // Set the target to the specified point

        // Place the camera X units away from the target
		const float focusDistance = 5.0f;
		m_position = m_target - direction * focusDistance; 
	}

    void Camera::Orbit(float deltaX, float deltaY)
    {
       const float sensitivity = 0.1f; // Adjust this value to control orbit speed

        m_yaw += deltaX * sensitivity;
        m_pitch += deltaY * sensitivity;

		m_pitch = glm::clamp(m_pitch, -89.0f, 89.0f); //Limit vertical rotation to avoid flipping
       
		// Calculate direction and current distance to the target
        glm::vec3 direction = CalculateDirection(m_yaw, m_pitch);
		float distance = glm::length(m_target - m_position);
        
		m_position = m_target - direction * distance; //Move around the target
	}

    void Camera::Save(nlohmann::json& j) const
    {
        j["Position"] = JsonUtils::Vec3ToJson(m_position);
        j["Target"] = JsonUtils::Vec3ToJson(m_target);
        j["Yaw"] = m_yaw;
        j["Pitch"] = m_pitch;
    }

    void Camera::Load(const nlohmann::json& j)
    {
        m_position = JsonUtils::GetVec3(j, "Position", m_position);
        m_target = JsonUtils::GetVec3(j, "Target", m_target);
        m_yaw = JsonUtils::GetFloat(j, "Yaw", m_yaw);
        m_pitch = JsonUtils::GetFloat(j, "Pitch", m_pitch);
    }

} // namespace BigBox
